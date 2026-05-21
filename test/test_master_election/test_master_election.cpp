#include <unity.h>
#include <string.h>
#include "../../src/weight_data.h"
#include "../../src/espnow_handler.h"
#include "../../src/master_election.h"

// ── Minimal-Mock für IEspNowHandler ──────────────────────────────────────────
struct MockEspNow : public IEspNowHandler {
    int broadcast_count = 0;
    EspNowMessage last_broadcast = {};

    bool begin(const MacAddress) override { return true; }

    bool broadcast(const EspNowMessage& msg) override {
        ++broadcast_count;
        last_broadcast = msg;
        return true;
    }

    bool send(const MacAddress, const EspNowMessage&) override { return true; }
    void update() override {}
    void set_receive_callback(WeightReceivedCallback) override {}
};

// ── Tests ─────────────────────────────────────────────────────────────────────

void test_election_broadcasts_candidate_on_begin() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    election.begin(own, 0);

    TEST_ASSERT_EQUAL(1, mock.broadcast_count);
    TEST_ASSERT_EQUAL((uint8_t)MessageType::CANDIDATE,
                      (uint8_t)mock.last_broadcast.type);
    TEST_ASSERT_TRUE(mac_equal(mock.last_broadcast.sender_mac, own));
    TEST_ASSERT_EQUAL_UINT32(0, mock.last_broadcast.timestamp);
}

void test_update_without_begin_stays_undecided() {
    MockEspNow mock;
    MasterElection election(mock);

    TEST_ASSERT_FALSE(election.update(DISCOVERY_WINDOW_MS + 1));
    TEST_ASSERT_FALSE(election.is_done());
    TEST_ASSERT_EQUAL((int)NodeRole::UNDECIDED, (int)election.role());
}

void test_election_undecided_before_window_expires() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    election.begin(own, 0);

    // Weit vor Ablauf des Fensters
    bool done = election.update(DISCOVERY_WINDOW_MS / 2);
    TEST_ASSERT_FALSE(done);
    TEST_ASSERT_EQUAL((int)NodeRole::UNDECIDED, (int)election.role());
}

void test_election_done_after_window_expires() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    election.begin(own, 0);

    bool done = election.update(DISCOVERY_WINDOW_MS + 1);
    TEST_ASSERT_TRUE(done);
    TEST_ASSERT_TRUE(election.is_done());
}

void test_master_announce_completes_election_early() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x90, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress master = {0x10, 0x00, 0x00, 0x00, 0x00, 0x01};
    election.begin(own, 0);

    EspNowMessage announce = {};
    announce.type = MessageType::MASTER_ANNOUNCE;
    mac_copy(announce.sender_mac, master);
    election.on_master_announce_received(announce);

    TEST_ASSERT_TRUE(election.is_done());
    TEST_ASSERT_EQUAL((int)NodeRole::SLAVE, (int)election.role());
    TEST_ASSERT_TRUE(mac_equal(election.master_mac(), master));
}

void test_single_node_becomes_master() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    election.begin(own, 0);

    // Keine weiteren Kandidaten -> eigene MAC gewinnt
    election.update(DISCOVERY_WINDOW_MS + 1);
    TEST_ASSERT_EQUAL((int)NodeRole::MASTER, (int)election.role());
}

void test_higher_mac_wins_becomes_master() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own    = {0x01, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress higher = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    election.begin(own, 0);

    EspNowMessage candidate_msg = {};
    candidate_msg.type = MessageType::CANDIDATE;
    mac_copy(candidate_msg.sender_mac, higher);
    election.on_candidate_received(candidate_msg);

    election.update(DISCOVERY_WINDOW_MS + 1);

    // Eigene MAC ist kleiner -> wir sind Slave
    TEST_ASSERT_EQUAL((int)NodeRole::SLAVE, (int)election.role());
    TEST_ASSERT_TRUE(mac_equal(election.master_mac(), higher));
}

void test_lower_mac_loses_we_become_master() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own   = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    MacAddress lower = {0x00, 0x00, 0x00, 0x00, 0x00, 0x01};

    election.begin(own, 0);

    EspNowMessage candidate_msg = {};
    candidate_msg.type = MessageType::CANDIDATE;
    mac_copy(candidate_msg.sender_mac, lower);
    election.on_candidate_received(candidate_msg);

    election.update(DISCOVERY_WINDOW_MS + 1);

    // Eigene MAC ist hoeher -> wir sind Master
    TEST_ASSERT_EQUAL((int)NodeRole::MASTER, (int)election.role());
}

void test_non_candidate_message_is_ignored() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x20, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress other = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    election.begin(own, 0);

    EspNowMessage msg = {};
    msg.type = MessageType::WEIGHT_REPORT;
    mac_copy(msg.sender_mac, other);
    election.on_candidate_received(msg);

    election.update(DISCOVERY_WINDOW_MS + 1);
    TEST_ASSERT_EQUAL((int)NodeRole::MASTER, (int)election.role());
    TEST_ASSERT_TRUE(mac_equal(election.master_mac(), own));
}

void test_highest_candidate_wins_across_multiple_messages() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own    = {0x10, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress lower  = {0x20, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress higher = {0xF0, 0x00, 0x00, 0x00, 0x00, 0x01};

    election.begin(own, 0);

    EspNowMessage first = {};
    first.type = MessageType::CANDIDATE;
    mac_copy(first.sender_mac, lower);
    election.on_candidate_received(first);

    EspNowMessage second = {};
    second.type = MessageType::CANDIDATE;
    mac_copy(second.sender_mac, higher);
    election.on_candidate_received(second);

    election.update(DISCOVERY_WINDOW_MS + 1);
    TEST_ASSERT_EQUAL((int)NodeRole::SLAVE, (int)election.role());
    TEST_ASSERT_TRUE(mac_equal(election.master_mac(), higher));
}

void test_master_ignores_lower_master_announce_after_election() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0xE0, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress lower_master = {0x10, 0x00, 0x00, 0x00, 0x00, 0x01};

    election.begin(own, 0);
    election.update(DISCOVERY_WINDOW_MS + 1);

    EspNowMessage announce = {};
    announce.type = MessageType::MASTER_ANNOUNCE;
    mac_copy(announce.sender_mac, lower_master);
    election.on_master_announce_received(announce);

    TEST_ASSERT_EQUAL((int)NodeRole::MASTER, (int)election.role());
    TEST_ASSERT_TRUE(mac_equal(election.master_mac(), own));
}

void test_master_switches_to_higher_master_announce() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x10, 0x00, 0x00, 0x00, 0x00, 0x01};
    MacAddress higher_master = {0xF0, 0x00, 0x00, 0x00, 0x00, 0x01};

    election.begin(own, 0);
    election.update(DISCOVERY_WINDOW_MS + 1);

    EspNowMessage announce = {};
    announce.type = MessageType::MASTER_ANNOUNCE;
    mac_copy(announce.sender_mac, higher_master);
    election.on_master_announce_received(announce);

    TEST_ASSERT_EQUAL((int)NodeRole::SLAVE, (int)election.role());
    TEST_ASSERT_TRUE(mac_equal(election.master_mac(), higher_master));
}

void test_candidate_ignored_after_election_done() {
    MockEspNow mock;
    MasterElection election(mock);

    MacAddress own = {0x80, 0x00, 0x00, 0x00, 0x00, 0x00};
    election.begin(own, 0);
    election.update(DISCOVERY_WINDOW_MS + 1);

    // Jetzt versucht ein neuer Kandidat mit sehr hoher MAC
    EspNowMessage late_candidate = {};
    late_candidate.type = MessageType::CANDIDATE;
    MacAddress late = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    mac_copy(late_candidate.sender_mac, late);
    election.on_candidate_received(late_candidate);

    // Rolle darf sich nicht mehr aendern
    TEST_ASSERT_EQUAL((int)NodeRole::MASTER, (int)election.role());
}

// ── Einstiegspunkt ────────────────────────────────────────────────────────────
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();

    RUN_TEST(test_election_broadcasts_candidate_on_begin);
    RUN_TEST(test_update_without_begin_stays_undecided);
    RUN_TEST(test_election_undecided_before_window_expires);
    RUN_TEST(test_election_done_after_window_expires);
    RUN_TEST(test_master_announce_completes_election_early);
    RUN_TEST(test_single_node_becomes_master);
    RUN_TEST(test_higher_mac_wins_becomes_master);
    RUN_TEST(test_lower_mac_loses_we_become_master);
    RUN_TEST(test_non_candidate_message_is_ignored);
    RUN_TEST(test_highest_candidate_wins_across_multiple_messages);
    RUN_TEST(test_master_ignores_lower_master_announce_after_election);
    RUN_TEST(test_master_switches_to_higher_master_announce);
    RUN_TEST(test_candidate_ignored_after_election_done);

    return UNITY_END();
}
