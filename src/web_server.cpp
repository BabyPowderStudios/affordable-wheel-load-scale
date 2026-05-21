#include "web_server.h"
#include <stdio.h>
#include <string.h>

// ── Platform-unabhängige HTML-Generierung ─────────────────────────────────────

static const char* BABYPOWDER_URL = "https://babypowderstudios.com";
static const char* BABYPOWDER_LOGO_DATA_URI =
    "data:image/webp;base64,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";
static const char* LIVE_UPDATE_SCRIPT = R"HTML(
<script>
(function() {
    var LOCALES = {
        de: {
            pageTitle: 'BabyPowderStudios Radlastwaage',
            menuOpen: 'Menü öffnen',
            menuClose: 'Menü schließen',
            menuTitle: 'Anzeige',
            menuCopy: 'Sprache für diese Ansicht wählen.',
            menuLanguageLabel: 'Sprache',
            menuNote: 'Die Auswahl wird in diesem Browser gespeichert.',
            heroEyebrow: 'Powered by',
            brandTagline: 'Details für dein Auto.',
            heroTitle: 'Radlastwaage',
            heroText: 'Präzise Radlast-, Achslast- und Kreuzlastwerte für Setup, Kalibrierung und schnelle Fahrwerksarbeit.',
            heroMeta: 'Maximale Passion - Minimaler Preis.',
            totalLabel: 'Gesamt',
            frontAxle: 'Vorderachse (VL+VR)',
            rearAxle: 'Hinterachse (HL+HR)',
            cross1: 'Kreuzwert (VL+HR)',
            cross2: 'Kreuzwert (VR+HL)',
            calibrationSummaryTitle: '&#x1F527; Kalibrierung',
            calibrationSummaryText: 'Eingeklappt, damit Tara und Kalibrierung nicht versehentlich ausgelöst werden.',
            calibrationHeading: '&#x1F527; Kalibrierung',
            calibrationSteps: '1. Waage leer lassen &rarr; <b>Tara setzen</b> klicken<br>2. Geeichtes Gewicht auflegen<br>3. Gewicht in kg eingeben &rarr; <b>Kalibrieren</b> klicken<br><span style="color:#a9c7ff">&#x26A0; Bei falschen Werten zuerst <b>Werkseinstellungen</b> klicken!</span>',
            wheelHeader: 'Rad',
            step1: 'Schritt 1',
            step23: 'Schritt 2 &amp; 3',
            tareSet: 'Tara setzen',
            weightPlaceholder: 'Gewicht (kg)',
            calibrate: 'Kalibrieren',
            tareAllButton: '&#x2716; Alle Nullpunkte setzen',
            factoryResetButton: '&#x21BA; Werkseinstellungen',
            otaSummaryTitle: '&#x21BB; Firmware-Update',
            otaSummaryText: 'Upload auf dem Master, Verteilung an alle online Waagen und automatische Selbstinstallation.',
            otaHeading: '&#x21BB; Firmware-Update',
            otaCopy: '1. Alle vier Waagen müssen online sein.<br>2. <b>firmware.bin</b> aus dem PlatformIO-Build hochladen.<br>3. Der Master speichert die Datei, die Slaves laden sie vom Master und installieren sie selbstständig.<br><span style="color:#a9c7ff">&#x26A0; Der Master aktualisiert sich zuletzt und startet danach neu.</span>',
            otaFileLabel: 'Firmware-Datei (.bin)',
            otaButton: 'Firmware verteilen',
            confirmReset: 'Kalibrierung wirklich zurücksetzen?',
            aboutTitle: 'Über dieses Projekt',
            aboutText: 'Diese Radlastwaage visualisiert Rad-, Achs- und Kreuzlasten direkt am Fahrzeug und unterstützt schnelles Setup, Kalibrierung und reproduzierbare Fahrwerksarbeit.',
            brandBody: '<strong>Details für dein Auto.</strong> BabyPowderStudios steht für gezielt entwickelte oder sorgfältig ausgewählte Performance- und Fahrwerksteile mit dem Anspruch: Maximale Passion - Minimaler Preis.',
            shopLink: 'Shop',
            aboutLink: 'Über uns',
            brandLogoAlt: 'BabyPowderStudios Logo',
            unitKg: 'kg',
            offlineLabel: 'offline'
        },
        en: {
            pageTitle: 'BabyPowderStudios Wheel Load Scale',
            menuOpen: 'Open menu',
            menuClose: 'Close menu',
            menuTitle: 'Display',
            menuCopy: 'Choose the language for this view.',
            menuLanguageLabel: 'Language',
            menuNote: 'This choice is stored in this browser.',
            heroEyebrow: 'Powered by',
            brandTagline: 'Details for your car.',
            heroTitle: 'Wheel Load Scale',
            heroText: 'Precise wheel, axle, and cross-weight values for setup, calibration, and fast suspension work.',
            heroMeta: 'Maximum passion - minimal price.',
            totalLabel: 'Total',
            frontAxle: 'Front axle (VL+VR)',
            rearAxle: 'Rear axle (HL+HR)',
            cross1: 'Cross weight (VL+HR)',
            cross2: 'Cross weight (VR+HL)',
            calibrationSummaryTitle: '&#x1F527; Calibration',
            calibrationSummaryText: 'Collapsed by default so tare and calibration are not triggered accidentally.',
            calibrationHeading: '&#x1F527; Calibration',
            calibrationSteps: '1. Leave the scale unloaded &rarr; click <b>Set tare</b><br>2. Place a known reference weight on the scale<br>3. Enter the weight in kg &rarr; click <b>Calibrate</b><br><span style="color:#a9c7ff">&#x26A0; If the values look wrong, use <b>Factory reset</b> first.</span>',
            wheelHeader: 'Wheel',
            step1: 'Step 1',
            step23: 'Steps 2 &amp; 3',
            tareSet: 'Set tare',
            weightPlaceholder: 'Weight (kg)',
            calibrate: 'Calibrate',
            tareAllButton: '&#x2716; Tare all scales',
            factoryResetButton: '&#x21BA; Factory reset',
            otaSummaryTitle: '&#x21BB; Firmware Update',
            otaSummaryText: 'Upload to the master, distribution to every online scale, and automatic self-installation.',
            otaHeading: '&#x21BB; Firmware Update',
            otaCopy: '1. All four scales must be online.<br>2. Upload the <b>firmware.bin</b> file from the PlatformIO build.<br>3. The master stores the file, the slaves download it from the master, and install it automatically.<br><span style="color:#a9c7ff">&#x26A0; The master updates itself last and then reboots.</span>',
            otaFileLabel: 'Firmware file (.bin)',
            otaButton: 'Deploy firmware',
            confirmReset: 'Reset calibration values?',
            aboutTitle: 'About this project',
            aboutText: 'This wheel load scale visualizes wheel, axle, and cross weights directly on the vehicle and supports fast setup, calibration, and repeatable suspension work.',
            brandBody: '<strong>Details for your car.</strong> BabyPowderStudios stands for purpose-built or carefully selected performance and suspension parts with one goal: maximum passion - minimal price.',
            shopLink: 'Shop',
            aboutLink: 'About us',
            brandLogoAlt: 'BabyPowderStudios logo',
            unitKg: 'kg',
            offlineLabel: 'offline'
        }
    };

    var currentLocale = 'de';
    var drawer = null;
    var drawerBackdrop = null;
    var drawerToggle = null;
    var drawerHideTimer = 0;
    var powderStorm = null;
    var powderActive = false;
    var lastShakeAt = 0;
    var lastMotionEnergy = null;
    var tickInFlight = false;

    function forEachNode(list, fn) {
        var index;
        for (index = 0; index < list.length; ++index) {
            fn(list[index], index);
        }
    }

    function t(key) {
        var dict = LOCALES[currentLocale] || LOCALES.de;
        return dict[key] || LOCALES.de[key] || key;
    }

    function setText(selector, key) {
        var node = document.querySelector(selector);
        if (node) {
            node.textContent = t(key);
        }
    }

    function setHtml(selector, key) {
        var node = document.querySelector(selector);
        if (node) {
            node.innerHTML = t(key);
        }
    }

    function setAttr(selector, attr, key) {
        var node = document.querySelector(selector);
        if (node) {
            node.setAttribute(attr, t(key));
        }
    }

    function setTextForAll(selector, key) {
        forEachNode(document.querySelectorAll(selector), function(node) {
            node.textContent = t(key);
        });
    }

    function setPlaceholderForAll(selector, key) {
        forEachNode(document.querySelectorAll(selector), function(node) {
            node.setAttribute('placeholder', t(key));
        });
    }

    function updateLocaleButtons() {
        forEachNode(document.querySelectorAll('.locale-option'), function(node) {
            var active = node.getAttribute('data-locale') === currentLocale;
            if (active) {
                node.classList.add('active');
            } else {
                node.classList.remove('active');
            }
            node.setAttribute('aria-pressed', active ? 'true' : 'false');
        });
    }

    function requestData(url, onSuccess, onError) {
        if (window.fetch) {
            window.fetch(url, { cache: 'no-store' })
                .then(function(r) { return r.json(); })
                .then(onSuccess)
                .catch(onError);
            return;
        }

        var request = new XMLHttpRequest();
        request.onreadystatechange = function() {
            if (request.readyState !== 4) {
                return;
            }

            if (request.status >= 200 && request.status < 300) {
                try {
                    onSuccess(JSON.parse(request.responseText));
                } catch (err) {
                    onError(err);
                }
                return;
            }

            onError(new Error('request_failed'));
        };
        request.open('GET', url, true);
        request.setRequestHeader('Cache-Control', 'no-store');
        request.send();
    }

    function detectLocale() {
        var stored;
        var browserLang;

        try {
            stored = window.localStorage.getItem('radlast-locale');
        } catch (err) {
            stored = null;
        }

        if (stored && LOCALES[stored]) {
            return stored;
        }

        browserLang = (navigator.language || 'de').toLowerCase();
        return browserLang.indexOf('en') === 0 ? 'en' : 'de';
    }

    function openDrawer() {
        if (!drawer || !drawerBackdrop || !drawerToggle) {
            return;
        }

        window.clearTimeout(drawerHideTimer);
        drawer.classList.add('open');
        drawerBackdrop.hidden = false;
        drawerBackdrop.classList.add('active');
        document.body.classList.add('drawer-open');
        drawer.setAttribute('aria-hidden', 'false');
        drawerToggle.setAttribute('aria-expanded', 'true');
    }

    function closeDrawer() {
        if (!drawer || !drawerBackdrop || !drawerToggle) {
            return;
        }

        drawer.classList.remove('open');
        drawerBackdrop.classList.remove('active');
        document.body.classList.remove('drawer-open');
        drawer.setAttribute('aria-hidden', 'true');
        drawerToggle.setAttribute('aria-expanded', 'false');
        drawerHideTimer = window.setTimeout(function() {
            drawerBackdrop.hidden = true;
        }, 240);
    }

    function setupDrawer() {
        drawer = document.getElementById('language-drawer');
        drawerBackdrop = document.getElementById('drawer-backdrop');
        drawerToggle = document.getElementById('menu-toggle');

        if (!drawer || !drawerBackdrop || !drawerToggle) {
            return;
        }

        drawerToggle.addEventListener('click', function() {
            if (drawer.classList.contains('open')) {
                closeDrawer();
            } else {
                openDrawer();
            }
        });

        drawerBackdrop.addEventListener('click', closeDrawer);
        document.getElementById('menu-close').addEventListener('click', closeDrawer);

        forEachNode(document.querySelectorAll('.locale-option'), function(node) {
            node.addEventListener('click', function() {
                applyTranslations(node.getAttribute('data-locale'));
                closeDrawer();
            });
        });

        document.addEventListener('keydown', function(event) {
            if (event.key === 'Escape') {
                closeDrawer();
            }
        });
    }

    function fmt(g) {
        return (g / 1000).toFixed(1);
    }

    function tick() {
        if (tickInFlight) {
            return;
        }

        tickInFlight = true;
        requestData('/data?ts=' + Date.now(), function(d) {
                var total = d.vl + d.vr + d.hl + d.hr;
                var front = d.vl + d.vr;
                var rear = d.hl + d.hr;

                forEachNode(['vl', 'vr', 'hl', 'hr'], function(pos) {
                    var ok = d[pos + '_ok'];
                    document.getElementById('c-' + pos).className = 'card' + (ok ? '' : ' offline-card');

                    var weight = document.getElementById('w-' + pos);
                    weight.className = 'weight' + (ok ? '' : ' offline');
                    weight.textContent = ok ? fmt(d[pos]) : '--';

                    document.getElementById('u-' + pos).textContent = ok ? t('unitKg') : t('offlineLabel');
                });

                document.getElementById('w-total').textContent = fmt(total);
                document.getElementById('w-front').textContent = fmt(front) + ' ' + t('unitKg');
                document.getElementById('w-rear').textContent = fmt(rear) + ' ' + t('unitKg');
                document.getElementById('w-fp').textContent = (total > 0 ? (front / total * 100) : 0).toFixed(1) + ' %';
                document.getElementById('w-rp').textContent = (total > 0 ? (rear / total * 100) : 0).toFixed(1) + ' %';
                document.getElementById('w-c1').textContent = fmt(d.vl + d.hr) + ' ' + t('unitKg');
                document.getElementById('w-c2').textContent = fmt(d.vr + d.hl) + ' ' + t('unitKg');
                tickInFlight = false;
            }, function() {
                tickInFlight = false;
            });
    }

    function applyTranslations(locale) {
        currentLocale = LOCALES[locale] ? locale : 'de';

        try {
            window.localStorage.setItem('radlast-locale', currentLocale);
        } catch (err) {}

        document.documentElement.lang = currentLocale;
        document.title = t('pageTitle');

        setAttr('#menu-toggle', 'aria-label', 'menuOpen');
        setAttr('#menu-toggle', 'title', 'menuOpen');
        setAttr('#menu-close', 'aria-label', 'menuClose');
        setAttr('#menu-close', 'title', 'menuClose');
        setAttr('.brand-logo', 'alt', 'brandLogoAlt');

        setText('#menu-title', 'menuTitle');
        setText('#menu-copy', 'menuCopy');
        setText('#menu-language-label', 'menuLanguageLabel');
        setText('#menu-note', 'menuNote');
        setText('.eyebrow', 'heroEyebrow');
        setText('.brand-tagline', 'brandTagline');
        setText('.hero-text-wrap h1', 'heroTitle');
        setText('.hero-text', 'heroText');
        setText('.meta-pill', 'heroMeta');
        setText('.center-label', 'totalLabel');
        setText('.stats .stat-card:nth-child(1) .stat-label', 'frontAxle');
        setText('.stats .stat-card:nth-child(2) .stat-label', 'rearAxle');
        setText('.stats .stat-card:nth-child(3) .stat-label', 'cross1');
        setText('.stats .stat-card:nth-child(4) .stat-label', 'cross2');
        setHtml('.cal-summary-title', 'calibrationSummaryTitle');
        setText('.cal-summary-text', 'calibrationSummaryText');
        setHtml('.cal-content h2', 'calibrationHeading');
        setHtml('.cal-steps', 'calibrationSteps');
        setText('.cal-table thead th:nth-child(1)', 'wheelHeader');
        setText('.cal-table thead th:nth-child(2)', 'step1');
        setText('.cal-table thead th:nth-child(3)', 'step23');
        setTextForAll('.cal-table tbody .btn-cal-tare', 'tareSet');
        setPlaceholderForAll('.cal-table tbody .cal-input', 'weightPlaceholder');
        setTextForAll('.cal-table tbody .btn-cal', 'calibrate');
        setHtml('.cal-actions .btn-tare', 'tareAllButton');
        setHtml('#reset-link', 'factoryResetButton');
        setHtml('#ota-summary-title', 'otaSummaryTitle');
        setText('#ota-summary-text', 'otaSummaryText');
        setHtml('#ota-heading', 'otaHeading');
        setHtml('#ota-copy', 'otaCopy');
        setAttr('#ota-file', 'aria-label', 'otaFileLabel');
        setAttr('#ota-file', 'title', 'otaFileLabel');
        setText('#ota-submit', 'otaButton');
        setText('.footer-grid .footer-card:nth-child(1) .footer-title', 'aboutTitle');
        setText('.footer-grid .footer-card:nth-child(1) p', 'aboutText');
        setHtml('.footer-grid .footer-card:nth-child(2) p', 'brandBody');
        setText('.footer-links a:nth-child(2)', 'shopLink');
        setText('.footer-links a:nth-child(3)', 'aboutLink');
        updateLocaleButtons();
        tick();
    }

    function bindResetConfirmation() {
        var resetLink = document.getElementById('reset-link');
        if (!resetLink) {
            return;
        }

        resetLink.addEventListener('click', function(event) {
            if (!window.confirm(t('confirmReset'))) {
                event.preventDefault();
            }
        });
    }

    function isPhoneLike() {
        return window.matchMedia('(max-width: 780px)').matches &&
            (('ontouchstart' in window) || navigator.maxTouchPoints > 0);
    }

    function ensurePowderStorm() {
        if (powderStorm) {
            return powderStorm;
        }

        powderStorm = document.createElement('div');
        powderStorm.className = 'powder-storm';
        powderStorm.setAttribute('aria-hidden', 'true');
        document.body.appendChild(powderStorm);
        return powderStorm;
    }

    function clearPowderStorm() {
        if (powderStorm) {
            powderStorm.innerHTML = '';
        }
    }

    function spawnPowderPuff(container) {
        var puff = document.createElement('span');
        var size = 10 + Math.random() * 16;

        puff.className = 'powder-puff';
        puff.style.left = (Math.random() * 100).toFixed(2) + '%';
        puff.style.width = size.toFixed(1) + 'px';
        puff.style.height = size.toFixed(1) + 'px';
        puff.style.setProperty('--drift', ((Math.random() * 180) - 90).toFixed(1) + 'px');
        puff.style.setProperty('--spin', ((Math.random() * 180) - 90).toFixed(1) + 'deg');
        puff.style.setProperty('--flake-opacity', (0.45 + Math.random() * 0.4).toFixed(2));
        puff.style.animationDuration = (0.95 + Math.random() * 0.65).toFixed(2) + 's';
        puff.style.animationDelay = (Math.random() * 0.22).toFixed(2) + 's';
        container.appendChild(puff);
    }

    function triggerPowderStorm() {
        var now = Date.now();
        var container;
        var index;

        if (!isPhoneLike() || powderActive || now - lastShakeAt < 4500) {
            return;
        }

        lastShakeAt = now;
        powderActive = true;
        container = ensurePowderStorm();

        clearPowderStorm();
        container.className = 'powder-storm active';
        document.body.classList.add('powder-burst');

        for (index = 0; index < 34; ++index) {
            spawnPowderPuff(container);
        }

        window.setTimeout(function() {
            container.className = 'powder-storm';
            document.body.classList.remove('powder-burst');
            powderActive = false;
        }, 1500);

        window.setTimeout(clearPowderStorm, 1900);
    }

    function handleMotion(event) {
        var acc;
        var energy;
        var delta;

        if (!isPhoneLike() || !event.accelerationIncludingGravity) {
            return;
        }

        acc = event.accelerationIncludingGravity;
        energy = Math.abs(acc.x || 0) + Math.abs(acc.y || 0) + Math.abs(acc.z || 0);

        if (lastMotionEnergy === null) {
            lastMotionEnergy = energy;
            return;
        }

        delta = Math.abs(energy - lastMotionEnergy);
        lastMotionEnergy = energy * 0.6 + lastMotionEnergy * 0.4;

        if (delta > 18) {
            triggerPowderStorm();
        }
    }

    function enableShakeListener() {
        window.addEventListener('devicemotion', handleMotion, { passive: true });
    }

    function setupShakeEasterEgg() {
        ensurePowderStorm();

        if (typeof window.DeviceMotionEvent === 'undefined') {
            return;
        }

        if (typeof window.DeviceMotionEvent.requestPermission === 'function') {
            window.addEventListener('touchstart', function requestMotionPermission() {
                window.DeviceMotionEvent.requestPermission()
                    .then(function(state) {
                        if (state === 'granted') {
                            enableShakeListener();
                        }
                    })
                    .catch(function() {});
            }, { passive: true, once: true });
            return;
        }

        enableShakeListener();
    }

    setupDrawer();
    bindResetConfirmation();
    applyTranslations(detectLocale());
    window.setInterval(tick, 1000);
    setupShakeEasterEgg();
})();
</script></body></html>)HTML";

// ── Hilfsfunktion: Rad-Karte für eine Position erzeugen ───────────────────────
// pid: Kleinbuchstaben-ID (z.B. "vl") für DOM-Elemente, die per JS aktualisiert werden.
static int write_wheel_card(char* buf, int buf_size, const NodeState nodes[], int node_count, WheelPosition pos, const char* pid) {
    const char* label = position_label(pos);
    float w_g = weight_for_position(nodes, node_count, pos);
    bool  active = false;
    for (int i = 0; i < node_count; ++i) {
        if (nodes[i].active && nodes[i].position == pos) { active = true; break; }
    }

    if (active) {
        return snprintf(buf, buf_size,
            "<div id=\"c-%s\" class=\"card\">"
            "<div class=\"pos-label\">%s</div>"
            "<div id=\"w-%s\" class=\"weight\">%.1f</div>"
            "<div id=\"u-%s\" class=\"unit\">kg</div>"
            "</div>",
            pid, label, pid, (double)(w_g / 1000.0f), pid);
    } else {
        return snprintf(buf, buf_size,
            "<div id=\"c-%s\" class=\"card offline-card\">"
            "<div class=\"pos-label\">%s</div>"
            "<div id=\"w-%s\" class=\"weight offline\">--</div>"
            "<div id=\"u-%s\" class=\"unit\">offline</div>"
            "</div>",
            pid, label, pid, pid);
    }
}

// ── Hilfsfunktion: Kalibrierzeile für eine Position erzeugen ─────────────────
static int write_calibration_row(char* buf, int buf_size, const char* pos_label) {
    return snprintf(buf, buf_size,
        "<tr>"
        "<td class=\"cal-pos\">%s</td>"
        "<td><a href=\"/calibrate/tare?pos=%s\" class=\"btn-cal-tare\">Tara setzen</a></td>"
        "<td>"
        "<form action=\"/calibrate/weight\" method=\"get\" style=\"display:inline\">"
        "<input type=\"hidden\" name=\"pos\" value=\"%s\">"
        "<input class=\"cal-input\" type=\"number\" name=\"weight\" placeholder=\"Gewicht (kg)\" min=\"0.001\" step=\"0.001\" required>"
        "<button class=\"btn-cal\" type=\"submit\">Kalibrieren</button>"
        "</form>"
        "</td>"
        "</tr>",
        pos_label, pos_label, pos_label);
}

int build_html(char* buf, int buf_size, const NodeState nodes[], int node_count) {
    int written = 0;

    // Gewichte pro Position (in Gramm)
    float vl_g = weight_for_position(nodes, node_count, WheelPosition::VL);
    float vr_g = weight_for_position(nodes, node_count, WheelPosition::VR);
    float hr_g = weight_for_position(nodes, node_count, WheelPosition::HR);
    float hl_g = weight_for_position(nodes, node_count, WheelPosition::HL);

    // Achslasten
    float front_g = vl_g + vr_g;   // Vorderachse
    float rear_g  = hr_g + hl_g;   // Hinterachse

    // Kreuzwerte
    float cross1_g = vl_g + hr_g;  // VL + HR (diagonal)
    float cross2_g = vr_g + hl_g;  // VR + HL (diagonal)

    // Gesamtgewicht
    float total_g  = total_weight_g(nodes, node_count);
    float total_kg = total_g / 1000.0f;

    // Prozentanteile Achslasten (0 wenn kein Gesamtgewicht)
    float front_pct = (total_g > 0.0f) ? (front_g / total_g * 100.0f) : 0.0f;
    float rear_pct  = (total_g > 0.0f) ? (rear_g  / total_g * 100.0f) : 0.0f;

    // HTML-Kopfbereich
    written += snprintf(buf + written, buf_size - written,
        "<!DOCTYPE html>"
        "<html lang=\"de\">"
        "<head>"
        "<meta charset=\"UTF-8\">"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        "<title>BabyPowderStudios Radlastwaage</title>"
        "<style>"
        ":root{--brand-blue:#0067FF;--brand-blue-strong:#005EE9;--ink:#0F172A;"
        "--ink-soft:#364151;--ice:#E7F6FF;--paper:#FFFFFF;--line:#D1DAE5;"
        "--night:#070614;--char:#222222}"
        "*{box-sizing:border-box}"
        "body{font-family:Arial,sans-serif;background:radial-gradient(circle at top,#13203a 0%%,#070614 58%%,#04030b 100%%);"
        "color:var(--paper);margin:0;padding:24px 16px 40px}"
        "a{color:inherit}"
        "body.drawer-open{overflow:hidden}"
        "body.powder-burst{overflow:hidden}"
        ".drawer-toggle{position:fixed;top:18px;right:18px;z-index:190;width:54px;height:54px;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:5px;border:none;border-radius:18px;background:rgba(15,23,42,0.86);color:var(--paper);box-shadow:0 14px 30px rgba(0,0,0,0.35);backdrop-filter:blur(14px);cursor:pointer}"
        ".drawer-toggle:hover{background:rgba(20,32,59,0.95)}"
        ".drawer-toggle-line{display:block;width:22px;height:2px;border-radius:999px;background:currentColor}"
        ".drawer-backdrop{position:fixed;inset:0;background:rgba(5,9,19,0.48);opacity:0;pointer-events:none;transition:opacity 0.22s ease;z-index:170}"
        ".drawer-backdrop.active{opacity:1;pointer-events:auto}"
        ".side-drawer{position:fixed;top:0;right:0;height:100vh;width:min(320px,86vw);padding:24px 18px 20px;background:rgba(7,6,20,0.96);border-left:1px solid rgba(209,218,229,0.14);box-shadow:-18px 0 36px rgba(0,0,0,0.35);transform:translateX(100%%);transition:transform 0.24s ease;z-index:180;display:flex;flex-direction:column;gap:18px}"
        ".side-drawer.open{transform:translateX(0)}"
        ".side-drawer-header{display:flex;align-items:flex-start;justify-content:space-between;gap:12px}"
        ".side-drawer-title{margin:0;color:var(--paper);font-size:1.02rem;font-weight:bold;letter-spacing:0.08em;text-transform:uppercase}"
        ".side-drawer-copy{margin:8px 0 0;color:#dce8ff;line-height:1.5;font-size:0.92rem}"
        ".side-drawer-close{border:none;background:rgba(255,255,255,0.06);color:var(--paper);width:40px;height:40px;border-radius:12px;cursor:pointer;font-size:1.15rem}"
        ".side-drawer-section{display:flex;flex-direction:column;gap:10px;padding-top:6px;border-top:1px solid rgba(209,218,229,0.12)}"
        ".side-drawer-label{font-size:0.76rem;letter-spacing:0.14em;text-transform:uppercase;color:#a9c7ff}"
        ".locale-switch{display:grid;grid-template-columns:1fr 1fr;gap:10px}"
        ".locale-option{padding:12px 14px;border-radius:16px;border:1px solid rgba(169,199,255,0.18);background:rgba(255,255,255,0.05);color:var(--paper);cursor:pointer;font-size:0.92rem;font-weight:bold}"
        ".locale-option.active{background:linear-gradient(135deg,rgba(0,103,255,0.9),rgba(0,78,200,0.85));border-color:rgba(169,199,255,0.5);box-shadow:0 12px 26px rgba(0,103,255,0.28)}"
        ".side-drawer-note{margin:0;color:#9eb8df;font-size:0.84rem;line-height:1.5}"
        ".page{max-width:980px;margin:0 auto}"
        ".hero{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:18px;"
        "padding:24px 92px 24px 24px;border-radius:24px;border:1px solid rgba(209,218,229,0.16);"
        "background:linear-gradient(135deg,rgba(15,23,42,0.96),rgba(0,103,255,0.22));"
        "box-shadow:0 18px 48px rgba(0,0,0,0.35);margin-bottom:22px}"
        ".brand-link{display:flex;align-items:center;gap:14px;padding:12px 16px;border-radius:18px;"
        "text-decoration:none;background:rgba(255,255,255,0.05);border:1px solid rgba(231,246,255,0.14)}"
        ".brand-logo{width:56px;height:54px;object-fit:contain;border-radius:14px;background:#fff;padding:6px;"
        "box-shadow:0 8px 24px rgba(0,0,0,0.28)}"
        ".brand-copy{display:flex;flex-direction:column;gap:3px}"
        ".eyebrow{font-size:0.72rem;letter-spacing:0.14em;text-transform:uppercase;color:#a9c7ff}"
        ".brand-name{font-size:1.1rem;font-weight:bold;color:var(--paper)}"
        ".brand-tagline{font-size:0.92rem;color:var(--ice)}"
        ".hero-text-wrap{max-width:470px}"
        "h1{margin:0;font-size:2.45rem;line-height:1.05;color:var(--paper)}"
        ".hero-text{margin:10px 0 0;color:var(--ice);line-height:1.6}"
        ".hero-meta{display:flex;flex-wrap:wrap;gap:10px;margin-top:16px}"
        ".meta-pill{display:inline-flex;align-items:center;gap:8px;padding:10px 14px;border-radius:999px;"
        "background:rgba(255,255,255,0.08);border:1px solid rgba(231,246,255,0.14);font-size:0.92rem}"
        ".meta-pill strong{color:var(--paper)}"
        "h2{color:var(--ice);font-size:0.98rem;margin:24px 0 10px;letter-spacing:0.12em;text-transform:uppercase}"
        ".car-layout{display:grid;grid-template-columns:1fr 180px 1fr;grid-template-rows:1fr 1fr;"
        "gap:14px;width:100%%;margin:0 auto;align-items:center}"
        ".card{background:rgba(255,255,255,0.06);border:1px solid rgba(209,218,229,0.12);"
        "border-radius:18px;padding:18px;text-align:center;backdrop-filter:blur(10px);"
        "box-shadow:0 10px 28px rgba(0,0,0,0.28)}"
        ".offline-card{opacity:0.5}"
        ".pos-label{font-size:1.05rem;font-weight:bold;color:#cfe0ff;margin-bottom:6px;letter-spacing:0.08em}"
        ".weight{font-size:2rem;font-weight:bold;color:var(--paper)}"
        ".unit{font-size:0.82rem;color:#cbd8f2;text-transform:uppercase;letter-spacing:0.16em}"
        ".offline{color:#8a97b3}"
        ".center-box{grid-column:2;grid-row:1/3;background:linear-gradient(180deg,#0067FF,#0d2d63);border-radius:22px;"
        "padding:16px;text-align:center;display:flex;flex-direction:column;justify-content:center;"
        "align-items:center;box-shadow:0 16px 36px rgba(0,61,160,0.45)}"
        ".center-label{font-size:0.82rem;color:rgba(255,255,255,0.82);margin-bottom:6px;letter-spacing:0.14em;text-transform:uppercase}"
        ".total-weight{font-size:2.3rem;font-weight:bold;color:var(--paper)}"
        ".stats{width:100%%;margin:18px auto;display:grid;grid-template-columns:1fr 1fr;gap:14px}"
        ".stat-card{background:rgba(255,255,255,0.06);border:1px solid rgba(209,218,229,0.12);"
        "border-radius:18px;padding:16px;text-align:center;box-shadow:0 10px 28px rgba(0,0,0,0.28)}"
        ".stat-label{font-size:0.8rem;color:#cbd8f2;margin-bottom:6px;letter-spacing:0.1em;text-transform:uppercase}"
        ".stat-value{font-size:1.4rem;font-weight:bold;color:var(--paper)}"
        ".stat-pct{font-size:0.9rem;color:#a9c7ff;margin-top:4px}"
        ".cross-value{color:#83bbff}"
        ".btn-tare{display:inline-block;padding:12px 32px;background:linear-gradient(135deg,#0067FF,#005EE9);color:#fff;"
        "border-radius:999px;text-decoration:none;font-size:1rem;font-weight:bold;box-shadow:0 14px 28px rgba(0,103,255,0.28)}"
        ".btn-tare:hover{background:linear-gradient(135deg,#1676ff,#004fca)}"
        ".cal-panel{width:100%%;margin:18px auto;background:rgba(255,255,255,0.06);border-radius:22px;"
        "border:1px solid rgba(209,218,229,0.12);box-shadow:0 12px 30px rgba(0,0,0,0.28);overflow:hidden}"
        ".cal-panel summary{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:20px 22px;cursor:pointer;list-style:none}"
        ".cal-panel summary::-webkit-details-marker{display:none}"
        ".cal-panel summary:hover{background:rgba(255,255,255,0.04)}"
        ".cal-summary-copy{display:flex;flex-direction:column;gap:6px}"
        ".cal-summary-title{color:var(--ice);font-size:0.98rem;letter-spacing:0.12em;text-transform:uppercase;font-weight:bold}"
        ".cal-summary-text{font-size:0.88rem;color:#d7e5ff;line-height:1.5}"
        ".cal-summary-icon{flex:0 0 auto;width:34px;height:34px;border-radius:999px;background:rgba(255,255,255,0.06);"
        "border:1px solid rgba(169,199,255,0.24);display:flex;align-items:center;justify-content:center;color:#cfe0ff;font-size:1.1rem}"
        ".cal-panel[open] .cal-summary-icon{transform:rotate(180deg)}"
        ".cal-content{padding:0 20px 20px;border-top:1px solid rgba(209,218,229,0.1)}"
        ".cal-content h2{color:var(--ice);margin:18px 0 12px;font-size:0.98rem;text-align:left}"
        ".cal-steps{font-size:0.88rem;color:#d7e5ff;margin:0 0 14px;line-height:1.7}"
        ".cal-table-wrap{overflow-x:auto}"
        ".cal-table{width:100%%;border-collapse:collapse}"
        ".cal-table td{padding:8px 4px;vertical-align:middle;border-top:1px solid rgba(209,218,229,0.1)}"
        ".cal-table thead th{padding:0 4px 10px;border-bottom:1px solid rgba(209,218,229,0.1)}"
        ".cal-pos{font-weight:bold;color:#cfe0ff;width:40px}"
        ".btn-cal-tare{display:inline-block;padding:7px 11px;background:rgba(255,255,255,0.05);color:var(--ice);"
        "border:1px solid rgba(169,199,255,0.26);border-radius:999px;text-decoration:none;font-size:0.85rem;white-space:nowrap}"
        ".btn-cal-tare:hover{background:rgba(255,255,255,0.1)}"
        ".cal-input{background:rgba(7,6,20,0.7);border:1px solid rgba(169,199,255,0.35);color:var(--paper);border-radius:10px;"
        "padding:8px 10px;width:130px;font-size:0.85rem}"
        ".btn-cal{padding:8px 12px;background:linear-gradient(135deg,#0067FF,#005EE9);color:#fff;border:none;border-radius:999px;"
        "font-size:0.85rem;cursor:pointer;margin-left:6px}"
        ".btn-cal:hover{background:linear-gradient(135deg,#1676ff,#004fca)}"
        ".cal-actions{display:flex;flex-wrap:wrap;justify-content:space-between;gap:12px;margin-top:14px}"
        ".cal-action-group{display:flex;flex-wrap:wrap;gap:12px;align-items:center}"
        ".site-footer{max-width:980px;margin:26px auto 0;padding:22px;border-radius:24px;"
        "background:rgba(255,255,255,0.05);border:1px solid rgba(209,218,229,0.12);box-shadow:0 12px 30px rgba(0,0,0,0.28)}"
        ".footer-grid{display:grid;grid-template-columns:minmax(0,1.6fr) minmax(260px,1fr);gap:18px}"
        ".footer-card{padding:4px 0}"
        ".footer-title{margin:0 0 10px;font-size:0.82rem;letter-spacing:0.14em;text-transform:uppercase;color:#a9c7ff}"
        ".footer-card p{margin:0 0 10px;color:#dce8ff;line-height:1.7}"
        ".footer-links{display:flex;flex-wrap:wrap;gap:10px;margin-top:12px}"
        ".footer-link{display:inline-flex;padding:9px 12px;border-radius:999px;text-decoration:none;"
        "background:rgba(255,255,255,0.05);border:1px solid rgba(169,199,255,0.24);color:var(--ice)}"
        ".footer-link:hover{background:rgba(255,255,255,0.11)}"
        ".footer-note{margin-top:14px;font-size:0.84rem;color:#a9c7ff}"
        ".powder-storm{position:fixed;inset:-12vh 0 0;pointer-events:none;overflow:hidden;opacity:0;z-index:120}"
        ".powder-storm.active{opacity:1}"
        ".powder-storm::before,.powder-storm::after{content:'';position:absolute;left:-10%%;right:-10%%;pointer-events:none;opacity:0}"
        ".powder-storm.active::before{top:-6vh;height:34vh;background:linear-gradient(180deg,rgba(244,247,255,0.92),rgba(244,247,255,0));filter:blur(16px);animation:powder-haze-top 1.25s ease-out forwards}"
        ".powder-storm.active::after{top:18vh;height:42vh;background:radial-gradient(circle at 50%% 40%%,rgba(235,241,250,0.32),rgba(235,241,250,0));filter:blur(22px);animation:powder-haze-mid 1.4s ease-out forwards}"
        ".powder-puff{position:absolute;top:-18vh;border-radius:999px;background:radial-gradient(circle at 35%% 35%%,rgba(255,255,255,0.96),rgba(237,242,248,0.84) 52%%,rgba(219,228,240,0.18) 76%%,rgba(219,228,240,0) 100%%);box-shadow:0 0 14px rgba(255,255,255,0.18);opacity:0;animation:powder-fall 1.3s linear forwards}"
        ".powder-burst .hero,.powder-burst .car-layout,.powder-burst .stats,.powder-burst .cal-panel,.powder-burst .site-footer{filter:saturate(0.88) brightness(0.97)}"
        "@keyframes powder-fall{0%%{transform:translate3d(0,-8vh,0) scale(0.82) rotate(0deg);opacity:0}12%%{opacity:var(--flake-opacity,0.78)}100%%{transform:translate3d(var(--drift,0px),112vh,0) scale(1.18) rotate(var(--spin,90deg));opacity:0}}"
        "@keyframes powder-haze-top{0%%{opacity:0}18%%{opacity:0.92}100%%{opacity:0;transform:translateY(18vh)}}"
        "@keyframes powder-haze-mid{0%%{opacity:0}24%%{opacity:0.34}100%%{opacity:0;transform:translateY(14vh)}}"
        "@media(max-width:780px){body{padding:18px 12px 32px}.drawer-toggle{top:12px;right:12px}.hero{padding:72px 20px 20px}.hero-text-wrap{max-width:none}"
        ".car-layout{grid-template-columns:1fr 1fr;grid-template-areas:'vl vr' 'total total' 'hl hr';grid-template-rows:auto auto auto}"
        "#c-vl{grid-area:vl}#c-vr{grid-area:vr}#c-hl{grid-area:hl}#c-hr{grid-area:hr}.center-box{grid-area:total;grid-column:1/3;grid-row:2;justify-self:stretch;width:100%%;min-height:150px}"
        ".stats{grid-template-columns:1fr}.cal-panel summary{padding:18px}.cal-content{padding:0 18px 18px}"
        ".cal-actions,.cal-action-group{flex-direction:column;align-items:stretch}.footer-grid{grid-template-columns:1fr}.brand-link{width:100%%}.side-drawer{width:min(320px,92vw)}}"
        "</style>"
        "</head>"
        "<body>"
        "<button id=\"menu-toggle\" class=\"drawer-toggle\" type=\"button\" aria-controls=\"language-drawer\" aria-expanded=\"false\" aria-label=\"Menü öffnen\" title=\"Menü öffnen\">"
        "<span class=\"drawer-toggle-line\"></span>"
        "<span class=\"drawer-toggle-line\"></span>"
        "<span class=\"drawer-toggle-line\"></span>"
        "</button>"
        "<div id=\"drawer-backdrop\" class=\"drawer-backdrop\" hidden></div>"
        "<aside id=\"language-drawer\" class=\"side-drawer\" aria-hidden=\"true\">"
        "<div class=\"side-drawer-header\">"
        "<div>"
        "<div id=\"menu-title\" class=\"side-drawer-title\">Anzeige</div>"
        "<p id=\"menu-copy\" class=\"side-drawer-copy\">Sprache für diese Ansicht wählen.</p>"
        "</div>"
        "<button id=\"menu-close\" class=\"side-drawer-close\" type=\"button\" aria-label=\"Menü schließen\" title=\"Menü schließen\">&#x2715;</button>"
        "</div>"
        "<div class=\"side-drawer-section\">"
        "<div id=\"menu-language-label\" class=\"side-drawer-label\">Sprache</div>"
        "<div class=\"locale-switch\">"
        "<button class=\"locale-option active\" type=\"button\" data-locale=\"de\" aria-pressed=\"true\">Deutsch</button>"
        "<button class=\"locale-option\" type=\"button\" data-locale=\"en\" aria-pressed=\"false\">English</button>"
        "</div>"
        "<p id=\"menu-note\" class=\"side-drawer-note\">Die Auswahl wird in diesem Browser gespeichert.</p>"
        "</div>"
        "</aside>"
        "<div class=\"page\">"
        "<div class=\"hero\">"
        "<a class=\"brand-link\" href=\"%s\" target=\"_blank\" rel=\"noopener noreferrer\">"
        "<img class=\"brand-logo\" src=\"%s\" alt=\"BabyPowderStudios Logo\">"
        "<span class=\"brand-copy\">"
        "<span class=\"eyebrow\">Powered by</span>"
        "<span class=\"brand-name\">BabyPowderStudios</span>"
        "<span class=\"brand-tagline\">Details für dein Auto.</span>"
        "</span>"
        "</a>"
        "<div class=\"hero-text-wrap\">"
        "<h1>Radlastwaage</h1>"
        "<p class=\"hero-text\">Präzise Radlast-, Achslast- und Kreuzlastwerte für Setup, Kalibrierung und schnelle Fahrwerksarbeit.</p>"
        "<div class=\"hero-meta\">"
        "<span class=\"meta-pill\">Maximale Passion - Minimaler Preis.</span>"
        "</div>"
        "</div>"
        "</div>"
        "<div class=\"car-layout\">",
        BABYPOWDER_URL, BABYPOWDER_LOGO_DATA_URI);

    // Rad-Karten: VL (oben links), Mitte-Box (spans 2 rows), VR (oben rechts)
    //             HL (unten links),                           HR (unten rechts)
    // Reihenfolge im Grid: VL, center (row-span), VR, HL, HR
    written += write_wheel_card(buf + written, buf_size - written, nodes, node_count, WheelPosition::VL, "vl");

    // Mittelbox (Gesamtgewicht)
    written += snprintf(buf + written, buf_size - written,
        "<div class=\"center-box\">"
        "<div class=\"center-label\">Gesamt</div>"
        "<div id=\"w-total\" class=\"total-weight\">%.1f</div>"
        "<div class=\"unit\">kg</div>"
        "</div>",
        (double)total_kg);

    written += write_wheel_card(buf + written, buf_size - written, nodes, node_count, WheelPosition::VR, "vr");
    written += write_wheel_card(buf + written, buf_size - written, nodes, node_count, WheelPosition::HL, "hl");
    written += write_wheel_card(buf + written, buf_size - written, nodes, node_count, WheelPosition::HR, "hr");

    written += snprintf(buf + written, buf_size - written, "</div>");

    // Achslasten und Kreuzwerte
    written += snprintf(buf + written, buf_size - written,
        "<div class=\"stats\">"
        "<div class=\"stat-card\">"
        "<div class=\"stat-label\">Vorderachse (VL+VR)</div>"
        "<div id=\"w-front\" class=\"stat-value\">%.1f kg</div>"
        "<div id=\"w-fp\" class=\"stat-pct\">%.1f %%</div>"
        "</div>"
        "<div class=\"stat-card\">"
        "<div class=\"stat-label\">Hinterachse (HL+HR)</div>"
        "<div id=\"w-rear\" class=\"stat-value\">%.1f kg</div>"
        "<div id=\"w-rp\" class=\"stat-pct\">%.1f %%</div>"
        "</div>"
        "<div class=\"stat-card\">"
        "<div class=\"stat-label\">Kreuzwert (VL+HR)</div>"
        "<div id=\"w-c1\" class=\"stat-value cross-value\">%.1f kg</div>"
        "</div>"
        "<div class=\"stat-card\">"
        "<div class=\"stat-label\">Kreuzwert (VR+HL)</div>"
        "<div id=\"w-c2\" class=\"stat-value cross-value\">%.1f kg</div>"
        "</div>"
        "</div>",
        (double)(front_g / 1000.0f), (double)front_pct,
        (double)(rear_g  / 1000.0f), (double)rear_pct,
        (double)(cross1_g / 1000.0f),
        (double)(cross2_g / 1000.0f));

    // Kalibrierungs-Sektion
    written += snprintf(buf + written, buf_size - written,
        "<details class=\"cal-panel\">"
        "<summary>"
        "<span class=\"cal-summary-copy\">"
        "<span class=\"cal-summary-title\">&#x1F527; Kalibrierung</span>"
        "<span class=\"cal-summary-text\">Eingeklappt, damit Tara und Kalibrierung nicht versehentlich ausgelöst werden.</span>"
        "</span>"
        "<span class=\"cal-summary-icon\">&#x2304;</span>"
        "</summary>"
        "<div class=\"cal-content\">"
        "<h2>&#x1F527; Kalibrierung</h2>"
        "<div class=\"cal-steps\">"
        "1. Waage leer lassen &rarr; <b>Tara setzen</b> klicken<br>"
        "2. Geeichtes Gewicht auflegen<br>"
        "3. Gewicht in kg eingeben &rarr; <b>Kalibrieren</b> klicken<br>"
        "<span style=\"color:#a9c7ff\">&#x26A0; Bei falschen Werten zuerst <b>Werkseinstellungen</b> klicken!</span>"
        "</div>"
        "<div class=\"cal-table-wrap\">"
        "<table class=\"cal-table\">"
        "<thead><tr>"
        "<th style=\"text-align:left;color:#cfe0ff;font-size:0.8rem\">Rad</th>"
        "<th style=\"text-align:left;color:#cfe0ff;font-size:0.8rem\">Schritt 1</th>"
        "<th style=\"text-align:left;color:#cfe0ff;font-size:0.8rem\">Schritt 2 &amp; 3</th>"
        "</tr></thead>"
        "<tbody>");

    written += write_calibration_row(buf + written, buf_size - written, "VL");
    written += write_calibration_row(buf + written, buf_size - written, "VR");
    written += write_calibration_row(buf + written, buf_size - written, "HL");
    written += write_calibration_row(buf + written, buf_size - written, "HR");

    written += snprintf(buf + written, buf_size - written,
        "</tbody></table>"
        "</div>"
        "<div class=\"cal-actions\">"
        "<div class=\"cal-action-group\">"
        "<a href=\"/tare\" class=\"btn-tare\">&#x2716; Alle Nullpunkte setzen</a>"
        "</div>"
        "<div class=\"cal-action-group\">"
        "<a id=\"reset-link\" href=\"/calibrate/reset\" class=\"btn-cal-tare\" "
        "style=\"color:#E7F6FF;border:1px solid rgba(169,199,255,0.35)\">"
        "&#x21BA; Werkseinstellungen"
        "</a>"
        "</div>"
        "</div>"
        "</div>"
        "</details>"
        "<details class=\"cal-panel\">"
        "<summary>"
        "<span class=\"cal-summary-copy\">"
        "<span id=\"ota-summary-title\" class=\"cal-summary-title\">&#x21BB; Firmware-Update</span>"
        "<span id=\"ota-summary-text\" class=\"cal-summary-text\">Upload auf dem Master, Verteilung an alle online Waagen und automatische Selbstinstallation.</span>"
        "</span>"
        "<span class=\"cal-summary-icon\">&#x2304;</span>"
        "</summary>"
        "<div class=\"cal-content\">"
        "<h2 id=\"ota-heading\">&#x21BB; Firmware-Update</h2>"
        "<div id=\"ota-copy\" class=\"cal-steps\">"
        "1. Alle vier Waagen müssen online sein.<br>"
        "2. <b>firmware.bin</b> aus dem PlatformIO-Build hochladen.<br>"
        "3. Der Master speichert die Datei, die Slaves laden sie vom Master und installieren sie selbstständig.<br>"
        "<span style=\"color:#a9c7ff\">&#x26A0; Der Master aktualisiert sich zuletzt und startet danach neu.</span>"
        "</div>"
        "<form id=\"ota-upload-form\" action=\"" OTA_UPLOAD_ROUTE "\" method=\"post\" enctype=\"multipart/form-data\">"
        "<input id=\"ota-file\" class=\"cal-input\" type=\"file\" name=\"firmware\" accept=\".bin,application/octet-stream\" required>"
        "<div class=\"cal-actions\">"
        "<div class=\"cal-action-group\">"
        "<button id=\"ota-submit\" type=\"submit\" class=\"btn-cal\">Firmware verteilen</button>"
        "</div>"
        "</div>"
        "</form>"
        "</div>"
        "</details>"
        "<footer class=\"site-footer\">"
        "<div class=\"footer-grid\">"
        "<div class=\"footer-card\">"
        "<div class=\"footer-title\">Über dieses Projekt</div>"
        "<p>Diese Radlastwaage visualisiert Rad-, Achs- und Kreuzlasten direkt am Fahrzeug und unterstützt schnelles Setup, Kalibrierung und reproduzierbare Fahrwerksarbeit.</p>"
        "</div>"
        "<div class=\"footer-card\">"
        "<div class=\"footer-title\">BabyPowderStudios</div>"
        "<p><strong>Details für dein Auto.</strong> BabyPowderStudios steht für gezielt entwickelte oder sorgfältig ausgewählte Performance- und Fahrwerksteile mit dem Anspruch: Maximale Passion - Minimaler Preis.</p>"
        "<div class=\"footer-links\">"
        "<a class=\"footer-link\" href=\"%s\" target=\"_blank\" rel=\"noopener noreferrer\">babypowderstudios.com</a>"
        "<a class=\"footer-link\" href=\"https://babypowderstudios.com/shop-2/\" target=\"_blank\" rel=\"noopener noreferrer\">Shop</a>"
        "<a class=\"footer-link\" href=\"https://babypowderstudios.com/ueber-uns/\" target=\"_blank\" rel=\"noopener noreferrer\">Über uns</a>"
        "</div>"
        "</div>"
        "</div>"
        "</footer>"
                "</div>",
        BABYPOWDER_URL);

        written += snprintf(buf + written, buf_size - written, "%s", LIVE_UPDATE_SCRIPT);

    return written;
}

// ESP32-specific web server implementation
#ifndef NATIVE_TEST
#include <WiFi.h>
#include <ESPmDNS.h>
#include <SPIFFS.h>
#include "config.h"

RadlastWebServer* RadlastWebServer::instance_ = nullptr;

int RadlastWebServer::active_node_count() const {
    int active = 0;
    for (int i = 0; i < node_count_; ++i) {
        if (nodes_[i].active) ++active;
    }
    return active;
}

void RadlastWebServer::set_ota_response(int code, const char* message) {
    ota_response_code_ = code;
    snprintf(ota_response_message_, sizeof(ota_response_message_), "%s", message ? message : "");
}

void RadlastWebServer::begin(const NodeState* nodes, int node_count) {
    nodes_      = nodes;
    node_count_ = node_count;

    if (running_) return;

    instance_   = this;

    // WiFi-Zugangspunkt starten
    WiFi.softAP(AP_SSID, AP_PASSWORD, WIFI_CHANNEL);

    spiffs_ready_ = SPIFFS.begin(true);

    // mDNS: Geraet erreichbar unter http://babypowderstudios.local
    MDNS.begin("babypowderstudios");

    // HTTP-Routen registrieren
    server_.on("/", handle_root_static);
    server_.on("/data", handle_data_static);
    server_.on("/tare", handle_tare_static);
    server_.on("/calibrate/tare", handle_calibrate_tare_static);
    server_.on("/calibrate/weight", handle_calibrate_weight_static);
    server_.on("/calibrate/reset", handle_calibrate_reset_static);
    server_.on(OTA_UPLOAD_ROUTE, HTTP_POST, handle_ota_upload_static, handle_ota_upload_data_static);
    server_.on(OTA_FIRMWARE_ROUTE, HTTP_GET, handle_ota_firmware_static);
    server_.on(OTA_REPORT_ROUTE, HTTP_GET, handle_ota_report_static);
    server_.onNotFound(handle_404_static);
    server_.begin();
    running_ = true;
}

void RadlastWebServer::stop() {
    if (!running_) return;
    server_.stop();
    MDNS.end();
    WiFi.softAPdisconnect(true);
    if (instance_ == this) instance_ = nullptr;
    running_ = false;
}

void RadlastWebServer::handle_client() {
    server_.handleClient();
}

void RadlastWebServer::on_root() {
    build_html(html_buf_, HTML_BUFFER_SIZE, nodes_, node_count_);
    server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    server_.sendHeader("Pragma", "no-cache");
    server_.sendHeader("Expires", "0");
    server_.send(200, "text/html", html_buf_);
}

void RadlastWebServer::on_data() {
    auto is_active = [&](WheelPosition pos) {
        for (int i = 0; i < node_count_; ++i)
            if (nodes_[i].active && nodes_[i].position == pos) return true;
        return false;
    };
    float vl = weight_for_position(nodes_, node_count_, WheelPosition::VL);
    float vr = weight_for_position(nodes_, node_count_, WheelPosition::VR);
    float hl = weight_for_position(nodes_, node_count_, WheelPosition::HL);
    float hr = weight_for_position(nodes_, node_count_, WheelPosition::HR);

    char json[128];
    snprintf(json, sizeof(json),
        "{\"vl\":%.1f,\"vr\":%.1f,\"hl\":%.1f,\"hr\":%.1f,"
        "\"vl_ok\":%s,\"vr_ok\":%s,\"hl_ok\":%s,\"hr_ok\":%s}",
        (double)vl, (double)vr, (double)hl, (double)hr,
        is_active(WheelPosition::VL) ? "true" : "false",
        is_active(WheelPosition::VR) ? "true" : "false",
        is_active(WheelPosition::HL) ? "true" : "false",
        is_active(WheelPosition::HR) ? "true" : "false");

    server_.sendHeader("Access-Control-Allow-Origin", "*");
    server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    server_.sendHeader("Pragma", "no-cache");
    server_.sendHeader("Expires", "0");
    server_.send(200, "application/json", json);
}

void RadlastWebServer::on_not_found() {
    server_.send(404, "text/plain", "Nicht gefunden");
}

void RadlastWebServer::on_tare() {
    if (tare_callback_) tare_callback_();
    server_.sendHeader("Location", "/");
    server_.send(303, "text/plain", "");
}

void RadlastWebServer::on_calibrate_tare() {
    String pos_str = server_.arg("pos");
    WheelPosition pos = position_from_string(pos_str.c_str());
    if (pos != WheelPosition::UNKNOWN && calibration_tare_callback_) {
        calibration_tare_callback_(pos);
    }
    server_.sendHeader("Location", "/");
    server_.send(303, "text/plain", "");
}

void RadlastWebServer::on_calibrate_reset() {
    if (calibration_reset_callback_) calibration_reset_callback_();
    server_.sendHeader("Location", "/");
    server_.send(303, "text/plain", "");
}

void RadlastWebServer::on_calibrate_weight() {
    String pos_str    = server_.arg("pos");
    String weight_str = server_.arg("weight");
    WheelPosition pos  = position_from_string(pos_str.c_str());
    float weight_kg    = (float)atof(weight_str.c_str());
    float weight_g     = weight_kg * 1000.0f;   // intern immer Gramm
    if (pos != WheelPosition::UNKNOWN && weight_g > 0.0f && calibration_weight_callback_) {
        calibration_weight_callback_(pos, weight_g);
    }
    server_.sendHeader("Location", "/");
    server_.send(303, "text/plain", "");
}

void RadlastWebServer::on_ota_upload_data() {
    HTTPUpload& upload = server_.upload();

    switch (upload.status) {
        case UPLOAD_FILE_START: {
            ota_upload_allowed_  = false;
            ota_upload_failed_   = false;
            ota_upload_received_ = 0;
            set_ota_response(500, "OTA-Upload konnte nicht gestartet werden.");

            if (!spiffs_ready_) {
                set_ota_response(500, "SPIFFS ist nicht verfügbar.");
                return;
            }

            if (active_node_count() < NUM_NODES) {
                set_ota_response(503, "Nicht alle Geräte sind online. OTA-Update wurde abgelehnt.");
                return;
            }

            if (firmware_upload_begin_callback_ && !firmware_upload_begin_callback_(upload.totalSize)) {
                set_ota_response(409, "Es läuft bereits ein Firmware-Update.");
                return;
            }

            size_t free_bytes = SPIFFS.totalBytes() - SPIFFS.usedBytes();
            if (upload.totalSize == 0 || upload.totalSize > free_bytes) {
                set_ota_response(507, "Nicht genug Speicherplatz für die Firmware im Master vorhanden.");
                return;
            }

            SPIFFS.remove(OTA_FIRMWARE_PATH);
            ota_upload_file_ = SPIFFS.open(OTA_FIRMWARE_PATH, FILE_WRITE);
            if (!ota_upload_file_) {
                set_ota_response(500, "Firmware-Datei konnte im Master nicht gespeichert werden.");
                return;
            }

            ota_upload_allowed_ = true;
            set_ota_response(200, "Firmware wurde gespeichert. Verteilung wird gestartet.");
            break;
        }

        case UPLOAD_FILE_WRITE:
            if (!ota_upload_allowed_ || ota_upload_failed_) return;
            if (!ota_upload_file_ || ota_upload_file_.write(upload.buf, upload.currentSize) != upload.currentSize) {
                ota_upload_failed_ = true;
                set_ota_response(500, "Fehler beim Schreiben der Firmware-Datei auf den Master.");
            } else {
                ota_upload_received_ += upload.currentSize;
            }
            break;

        case UPLOAD_FILE_END:
            if (ota_upload_file_) ota_upload_file_.close();

            if (!ota_upload_allowed_ || ota_upload_failed_) {
                SPIFFS.remove(OTA_FIRMWARE_PATH);
                return;
            }

            if (firmware_upload_complete_callback_ &&
                !firmware_upload_complete_callback_(ota_upload_received_)) {
                SPIFFS.remove(OTA_FIRMWARE_PATH);
                set_ota_response(500, "Firmware wurde gespeichert, konnte aber nicht an die Slaves verteilt werden.");
                return;
            }

            set_ota_response(200, "Firmware wurde hochgeladen. Die Slaves laden das Update jetzt vom Master.");
            break;

        case UPLOAD_FILE_ABORTED:
            if (ota_upload_file_) ota_upload_file_.close();
            SPIFFS.remove(OTA_FIRMWARE_PATH);
            ota_upload_allowed_ = false;
            ota_upload_failed_  = true;
            set_ota_response(499, "OTA-Upload wurde abgebrochen.");
            break;

        default:
            break;
    }
}

void RadlastWebServer::on_ota_upload() {
    char response[512];
    snprintf(response, sizeof(response),
        "<!doctype html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        "<title>Firmware-Update</title></head><body style=\"font-family:sans-serif;padding:24px;background:#0b1220;color:#e7f6ff\">"
        "<h1>Firmware-Update</h1><p>%s</p><p><a href=\"/\" style=\"color:#9ed0ff\">Zurück zum Dashboard</a></p>"
        "<script>setTimeout(function(){window.location.href='/'}, 3000);</script></body></html>",
        ota_response_message_);
    server_.send(ota_response_code_, "text/html; charset=utf-8", response);
}

void RadlastWebServer::on_ota_firmware() {
    if (!spiffs_ready_ || !SPIFFS.exists(OTA_FIRMWARE_PATH)) {
        server_.send(404, "text/plain", "Firmware-Datei nicht vorhanden");
        return;
    }

    File file = SPIFFS.open(OTA_FIRMWARE_PATH, FILE_READ);
    if (!file) {
        server_.send(500, "text/plain", "Firmware-Datei konnte nicht geoeffnet werden");
        return;
    }

    server_.sendHeader("Cache-Control", "no-store");
    server_.streamFile(file, "application/octet-stream");
    file.close();
}

void RadlastWebServer::on_ota_report() {
    WheelPosition pos = position_from_string(server_.arg("pos").c_str());
    String result = server_.arg("result");
    uint32_t session_id = (uint32_t)strtoul(server_.arg("sid").c_str(), nullptr, 10);

    if (pos != WheelPosition::UNKNOWN && firmware_report_callback_) {
        firmware_report_callback_(pos, result == "ok", session_id);
    }

    server_.send(204, "text/plain", "");
}
#endif // !NATIVE_TEST
