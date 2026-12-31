/* AutoPulse AI — Progressive Enhancement & Interactive Client Features */
(function () {
    "use strict";

    function showToast(message) {
        const root = document.getElementById("toast-root");
        if (!root) return;
        const el = document.createElement("div");
        el.className = "toast";
        el.textContent = message;
        root.appendChild(el);
        setTimeout(() => {
            el.style.opacity = "0";
            el.style.transition = "opacity 0.3s ease";
            setTimeout(() => el.remove(), 320);
        }, 3600);
    }

    // 1. Dark / Light Theme Persistence
    const htmlEl = document.documentElement;
    const savedTheme = localStorage.getItem("autopulse-theme");
    if (savedTheme === "dark" || savedTheme === "light") {
        htmlEl.setAttribute("data-theme", savedTheme);
    }
    const themeBtn = document.getElementById("theme-toggle");
    if (themeBtn) {
        themeBtn.addEventListener("click", () => {
            const next = htmlEl.getAttribute("data-theme") === "dark" ? "light" : "dark";
            htmlEl.setAttribute("data-theme", next);
            localStorage.setItem("autopulse-theme", next);
            showToast(next === "dark" ? "Switched to Midnight Dark theme" : "Switched to Aurora Light theme");
        });
    }

    // 2. Auth Page Tab Switcher & Password Toggle
    const tabBtns = document.querySelectorAll(".tab-btn[data-tab]");
    tabBtns.forEach((btn) => {
        btn.addEventListener("click", () => {
            const targetId = btn.getAttribute("data-tab");
            tabBtns.forEach((b) => b.classList.remove("active"));
            document.querySelectorAll(".tab-panel").forEach((p) => p.classList.remove("active"));
            btn.classList.add("active");
            const panel = document.getElementById(targetId);
            if (panel) panel.classList.add("active");
        });
    });

    document.querySelectorAll(".pw-toggle").forEach((btn) => {
        btn.addEventListener("click", () => {
            const input = btn.parentElement.querySelector("input");
            if (!input) return;
            const show = input.type === "password";
            input.type = show ? "text" : "password";
            btn.textContent = show ? "Hide" : "Show";
        });
    });

    // 3. Quick Date Chips on Recommendation / Slot Pages
    function formatLocalDate(dateObj) {
        const y = dateObj.getFullYear();
        const m = String(dateObj.getMonth() + 1).padStart(2, "0");
        const d = String(dateObj.getDate()).padStart(2, "0");
        return y + "-" + m + "-" + d;
    }

    const dateInput = document.getElementById("service-date-input");
    document.querySelectorAll(".chip-btn[data-offset]").forEach((btn) => {
        btn.addEventListener("click", () => {
            if (!dateInput) return;
            const offset = parseInt(btn.getAttribute("data-offset"), 10) || 0;
            const base = new Date();
            base.setDate(base.getDate() + offset);
            dateInput.value = formatLocalDate(base);
            showToast("Selected date: " + dateInput.value);
        });
    });

    // 4. Voice Booking Assistant (Web Speech API)
    const voiceBtn = document.getElementById("voice-book-btn");
    const voiceStatus = document.getElementById("voice-status");
    if (voiceBtn && voiceStatus) {
        const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
        voiceBtn.addEventListener("click", () => {
            if (!SpeechRecognition) {
                voiceStatus.textContent =
                    "Voice recognition isn't supported in this browser. Pick a date above or use Chrome/Edge.";
                showToast("Voice API unavailable in this browser");
                return;
            }
            const recognition = new SpeechRecognition();
            recognition.lang = "en-US";
            recognition.interimResults = false;
            voiceBtn.classList.add("listening");
            voiceStatus.textContent = "Listening... say 'tomorrow', 'today', or 'in 3 days'.";

            recognition.onresult = (event) => {
                const spoken = (event.results[0][0].transcript || "").toLowerCase();
                voiceStatus.textContent = 'Heard: "' + spoken + '"';
                const target = new Date();
                let matched = false;
                if (spoken.includes("tomorrow")) {
                    target.setDate(target.getDate() + 1);
                    matched = true;
                } else if (spoken.includes("today")) {
                    matched = true;
                } else if (spoken.includes("week")) {
                    target.setDate(target.getDate() + 7);
                    matched = true;
                } else {
                    const m = spoken.match(/in\s+(\d+)\s+day/);
                    if (m) {
                        target.setDate(target.getDate() + Math.min(90, parseInt(m[1], 10)));
                        matched = true;
                    }
                }
                if (matched && dateInput) {
                    dateInput.value = formatLocalDate(target);
                    showToast("Voice set date to " + dateInput.value + " — opening slots!");
                    const form = document.getElementById("book-date-form");
                    if (form) setTimeout(() => form.submit(), 650);
                }
            };
            recognition.onerror = () => {
                voiceStatus.textContent = "Couldn't hear that clearly — please try again.";
            };
            recognition.onend = () => {
                voiceBtn.classList.remove("listening");
            };
            recognition.start();
        });
    }

    // 5. Google Maps Platform + GPS Nearby Service Centers (Haversine, Directions, Places)
    const gpsBtn = document.getElementById("locate-gps-btn");
    const placesBtn = document.getElementById("places-search-btn");
    const centersList = document.getElementById("gps-centers-list");
    const mapContainer = document.getElementById("autopulse-map");
    const mapStatusText = document.getElementById("map-status-text");
    const dirSummary = document.getElementById("directions-summary");
    const openDirLink = document.getElementById("open-gmaps-directions");

    let gMap = null;
    let gInfo = null;
    let gMarkers = [];
    let gPlacesMarkers = [];
    let gUserMarker = null;
    let gDirectionsService = null;
    let gDirectionsRenderer = null;
    let userLocation = null;

    function haversineKm(lat1, lon1, lat2, lon2) {
        const R = 6371;
        const dLat = ((lat2 - lat1) * Math.PI) / 180;
        const dLon = ((lon2 - lon1) * Math.PI) / 180;
        const a =
            Math.sin(dLat / 2) * Math.sin(dLat / 2) +
            Math.cos((lat1 * Math.PI) / 180) *
                Math.cos((lat2 * Math.PI) / 180) *
                Math.sin(dLon / 2) *
                Math.sin(dLon / 2);
        return R * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
    }

    function escapeHtmlAttr(str) {
        const d = document.createElement("div");
        d.textContent = str || "";
        return d.innerHTML;
    }

    function updateDirectionsHref(lat, lon) {
        if (!openDirLink) return;
        const origin = userLocation ? "&origin=" + userLocation.lat + "," + userLocation.lng : "";
        openDirLink.href =
            "https://www.google.com/maps/dir/?api=1" + origin + "&destination=" + lat + "," + lon;
    }

    function routeToCenter(destLat, destLon, name) {
        updateDirectionsHref(destLat, destLon);
        if (!gMap || !gDirectionsService || !gDirectionsRenderer || !userLocation) return;
        gDirectionsService.route(
            {
                origin: userLocation,
                destination: { lat: destLat, lng: destLon },
                travelMode: window.google.maps.TravelMode.DRIVING,
            },
            (res, status) => {
                if (status === "OK" && res && res.routes[0] && res.routes[0].legs[0]) {
                    gDirectionsRenderer.setDirections(res);
                    const leg = res.routes[0].legs[0];
                    if (dirSummary) {
                        dirSummary.classList.remove("hidden");
                        dirSummary.innerHTML =
                            "<span>Route to <strong>" + escapeHtmlAttr(name) + "</strong>: " +
                            escapeHtmlAttr(leg.distance.text) + " &middot; " +
                            escapeHtmlAttr(leg.duration.text) + " drive</span>" +
                            '<a class="btn btn-soft-sm" target="_blank" rel="noopener noreferrer" href="' +
                            openDirLink.href + '">Launch Navigation &rarr;</a>';
                    }
                }
            }
        );
    }

    function focusCenterItem(item) {
        if (!item) return;
        const lat = parseFloat(item.dataset.lat);
        const lon = parseFloat(item.dataset.lon);
        const name = item.dataset.name || "AutoPulse Service Center";
        const addr = item.dataset.address || "";
        if (Number.isNaN(lat) || Number.isNaN(lon)) return;

        if (centersList) {
            centersList.querySelectorAll(".center-item").forEach((el) => el.classList.remove("is-selected"));
        }
        item.classList.add("is-selected");
        updateDirectionsHref(lat, lon);

        const iframe = document.getElementById("google-maps-iframe");
        if (iframe && mapContainer && mapContainer.dataset.mode === "embed") {
            iframe.src =
                "https://www.google.com/maps?q=" + lat + "," + lon +
                "&z=14&output=embed";
            if (mapStatusText) mapStatusText.textContent = "Focused on " + name;
            return;
        }

        if (gMap) {
            gMap.panTo({ lat, lng: lon });
            gMap.setZoom(14);
            const match = gMarkers.find((m) => m.centerId === item.dataset.id);
            if (match && gInfo) {
                gInfo.setContent(
                    '<div class="gm-info"><h4>' + escapeHtmlAttr(name) + "</h4>" +
                    "<p>" + escapeHtmlAttr(addr) + "</p>" +
                    '<a target="_blank" rel="noopener noreferrer" href="' +
                    "https://www.google.com/maps/dir/?api=1&destination=" + lat + "," + lon +
                    '">Get Directions &rarr;</a></div>'
                );
                gInfo.open(gMap, match.marker);
            }
            if (userLocation) routeToCenter(lat, lon, name);
            if (mapStatusText) mapStatusText.textContent = "Focused on " + name;
        }
    }

    if (centersList) {
        centersList.querySelectorAll(".center-item").forEach((item) => {
            item.addEventListener("click", (e) => {
                if (e.target.closest("a")) return;
                focusCenterItem(item);
            });
            item.addEventListener("keydown", (e) => {
                if (e.key === "Enter" || e.key === " ") {
                    e.preventDefault();
                    focusCenterItem(item);
                }
            });
        });
    }

    function darkMapStyles() {
        return [
            { elementType: "geometry", stylers: [{ color: "#0f172a" }] },
            { elementType: "labels.text.stroke", stylers: [{ color: "#0f172a" }] },
            { elementType: "labels.text.fill", stylers: [{ color: "#94a3b8" }] },
            { featureType: "road", elementType: "geometry", stylers: [{ color: "#1e293b" }] },
            { featureType: "road.highway", elementType: "geometry", stylers: [{ color: "#312e81" }] },
            { featureType: "water", elementType: "geometry", stylers: [{ color: "#083344" }] },
            { featureType: "poi.park", elementType: "geometry", stylers: [{ color: "#064e3b" }] },
        ];
    }

    // Callback invoked automatically by Google Maps JS SDK when GOOGLE_MAPS_API_KEY is set.
    window.initAutoPulseMap = function () {
        if (!mapContainer || !window.google || !window.google.maps) return;
        const defLat = parseFloat(mapContainer.dataset.defaultLat) || 6.9271;
        const defLon = parseFloat(mapContainer.dataset.defaultLon) || 79.8612;
        const isDark = htmlEl.getAttribute("data-theme") === "dark";

        gMap = new window.google.maps.Map(mapContainer, {
            center: { lat: defLat, lng: defLon },
            zoom: 12,
            mapTypeControl: false,
            streetViewControl: false,
            fullscreenControl: true,
            styles: isDark ? darkMapStyles() : [],
        });
        gInfo = new window.google.maps.InfoWindow();
        gDirectionsService = new window.google.maps.DirectionsService();
        gDirectionsRenderer = new window.google.maps.DirectionsRenderer({
            map: gMap,
            suppressMarkers: false,
            polylineOptions: { strokeColor: "#4f46e5", strokeWeight: 5 },
        });

        const bounds = new window.google.maps.LatLngBounds();
        const items = centersList ? Array.from(centersList.querySelectorAll(".center-item")) : [];
        items.forEach((item, idx) => {
            const lat = parseFloat(item.dataset.lat);
            const lon = parseFloat(item.dataset.lon);
            if (Number.isNaN(lat) || Number.isNaN(lon)) return;
            const colors = ["#4f46e5", "#06b6d4", "#10b981", "#ec4899"];
            const marker = new window.google.maps.Marker({
                position: { lat, lng: lon },
                map: gMap,
                title: item.dataset.name || "AutoPulse Center",
                label: { text: String(idx + 1), color: "#ffffff", fontWeight: "700" },
                icon: {
                    path: window.google.maps.SymbolPath.CIRCLE,
                    scale: 13,
                    fillColor: colors[idx % colors.length],
                    fillOpacity: 1,
                    strokeColor: "#ffffff",
                    strokeWeight: 2.5,
                },
            });
            marker.addListener("click", () => focusCenterItem(item));
            gMarkers.push({ centerId: item.dataset.id, marker });
            bounds.extend({ lat, lng: lon });
        });
        if (items.length > 1) gMap.fitBounds(bounds);
        if (mapStatusText) mapStatusText.textContent = "Google Maps JS API active (" + gMarkers.length + " centers)";
    };

    if (themeBtn) {
        themeBtn.addEventListener("click", () => {
            if (gMap) {
                const isDark = htmlEl.getAttribute("data-theme") === "dark";
                gMap.setOptions({ styles: isDark ? darkMapStyles() : [] });
            }
        });
    }

    if (placesBtn) {
        placesBtn.addEventListener("click", () => {
            if (!gMap || !window.google || !window.google.maps.places) {
                showToast("Google Places library is loading — try again in a moment.");
                return;
            }
            const center = userLocation || gMap.getCenter();
            const service = new window.google.maps.places.PlacesService(gMap);
            service.nearbySearch(
                { location: center, radius: 5000, type: "car_repair" },
                (results, status) => {
                    gPlacesMarkers.forEach((m) => m.setMap(null));
                    gPlacesMarkers = [];
                    if (status !== window.google.maps.places.PlacesServiceStatus.OK || !results) {
                        showToast("No extra nearby workshops found via Places API.");
                        return;
                    }
                    results.slice(0, 8).forEach((place) => {
                        if (!place.geometry || !place.geometry.location) return;
                        const m = new window.google.maps.Marker({
                            map: gMap,
                            position: place.geometry.location,
                            title: place.name,
                            icon: {
                                path: window.google.maps.SymbolPath.CIRCLE,
                                scale: 7,
                                fillColor: "#f59e0b",
                                fillOpacity: 0.9,
                                strokeColor: "#ffffff",
                                strokeWeight: 1.5,
                            },
                        });
                        m.addListener("click", () => {
                            gInfo.setContent(
                                '<div class="gm-info"><h4>' + escapeHtmlAttr(place.name) + "</h4>" +
                                "<p>" + escapeHtmlAttr(place.vicinity || "") + "</p>" +
                                (place.rating ? "<p>Rating: " + place.rating + " &#9733;</p>" : "") +
                                "</div>"
                            );
                            gInfo.open(gMap, m);
                        });
                        gPlacesMarkers.push(m);
                    });
                    if (mapStatusText) {
                        mapStatusText.textContent =
                            "Showing " + gMarkers.length + " certified + " + gPlacesMarkers.length + " nearby workshops";
                    }
                    showToast("Loaded " + gPlacesMarkers.length + " nearby repair shops from Google Places!");
                }
            );
        });
    }

    if (gpsBtn && centersList) {
        gpsBtn.addEventListener("click", () => {
            if (!navigator.geolocation) {
                showToast("GPS geolocation not supported in this browser");
                return;
            }
            gpsBtn.disabled = true;
            const origHtml = gpsBtn.innerHTML;
            gpsBtn.textContent = "Locating...";
            navigator.geolocation.getCurrentPosition(
                (pos) => {
                    userLocation = { lat: pos.coords.latitude, lng: pos.coords.longitude };
                    const items = Array.from(centersList.querySelectorAll(".center-item"));
                    items.forEach((item) => {
                        const lat = parseFloat(item.dataset.lat);
                        const lon = parseFloat(item.dataset.lon);
                        const km = haversineKm(userLocation.lat, userLocation.lng, lat, lon);
                        item.dataset.distance = km;
                        const pill = item.querySelector(".dist-pill");
                        if (pill) pill.textContent = km.toFixed(1) + " km";
                    });
                    items
                        .sort((a, b) => parseFloat(a.dataset.distance) - parseFloat(b.dataset.distance))
                        .forEach((el) => centersList.appendChild(el));

                    if (gMap) {
                        if (gUserMarker) gUserMarker.setMap(null);
                        gUserMarker = new window.google.maps.Marker({
                            position: userLocation,
                            map: gMap,
                            title: "Your Location",
                            icon: {
                                path: window.google.maps.SymbolPath.CIRCLE,
                                scale: 9,
                                fillColor: "#3b82f6",
                                fillOpacity: 1,
                                strokeColor: "#ffffff",
                                strokeWeight: 3,
                            },
                        });
                    }
                    if (items[0]) focusCenterItem(items[0]);
                    gpsBtn.disabled = false;
                    gpsBtn.innerHTML = origHtml;
                    showToast("Sorted centers by your GPS location & updated Google Maps!");
                },
                () => {
                    gpsBtn.disabled = false;
                    gpsBtn.innerHTML = origHtml;
                    showToast("Location permission denied — showing default centers");
                },
                { timeout: 6000 }
            );
        });
    }

    // 6. Notification Center Filters & Live Background Polling
    const notifFeed = document.getElementById("notifications-feed");
    const navBadge = document.getElementById("nav-unread-badge");
    const notifFilterBtns = document.querySelectorAll(".filter-pill[data-notif-filter]");
    notifFilterBtns.forEach((btn) => {
        btn.addEventListener("click", () => {
            const mode = btn.getAttribute("data-notif-filter");
            notifFilterBtns.forEach((b) => b.classList.remove("active"));
            btn.classList.add("active");
            if (!notifFeed) return;
            notifFeed.querySelectorAll(".notif-card").forEach((card) => {
                const isRead = card.getAttribute("data-read") === "1";
                card.style.display = mode === "unread" && isRead ? "none" : "flex";
            });
        });
    });

    function escapeText(str) {
        const div = document.createElement("div");
        div.textContent = str;
        return div.innerHTML;
    }

    if (navBadge) {
        let lastKnownCount = parseInt(navBadge.textContent, 10) || 0;
        let lastMaxId = 0;
        if (notifFeed) {
            notifFeed.querySelectorAll(".notif-card[data-notif-id]").forEach((c) => {
                lastMaxId = Math.max(lastMaxId, parseInt(c.dataset.notifId, 10) || 0);
            });
        }

        const pollNotifications = () => {
            fetch("/api/notifications", { headers: { Accept: "application/json" } })
                .then((res) => (res.ok ? res.json() : null))
                .then((items) => {
                    if (!Array.isArray(items)) return;
                    const unread = items.filter((n) => !n.read).length;
                    navBadge.textContent = String(unread);
                    navBadge.classList.toggle("hidden", unread === 0);

                    const maxId = items.reduce((m, n) => Math.max(m, n.id || 0), 0);
                    if (lastMaxId > 0 && maxId > lastMaxId) {
                        const newest = items.find((n) => n.id === maxId);
                        if (newest) showToast("New Alert: " + newest.message);
                    }
                    if (notifFeed && maxId !== lastMaxId) {
                        const csrf = notifFeed.getAttribute("data-csrf") || "";
                        notifFeed.innerHTML = items
                            .slice()
                            .reverse()
                            .map((n) => {
                                const msg = String(n.message || "");
                                let kind = "info";
                                if (msg.includes("Reminder:")) kind = "reminder";
                                else if (msg.includes("COMPLETED")) kind = "completed";
                                else if (msg.includes("IN_SERVICE")) kind = "service";
                                else if (msg.includes("CANCELLED")) kind = "cancelled";
                                const form = n.read
                                    ? ""
                                    : '<form method="post" action="/notifications/read" class="inline-form">' +
                                      '<input type="hidden" name="csrf" value="' + escapeText(csrf) + '">' +
                                      '<input type="hidden" name="id" value="' + n.id + '">' +
                                      '<button type="submit" class="btn-soft-sm">Mark as read</button></form>';
                                return (
                                    '<article class="notif-card glass-card kind-' + kind +
                                    (n.read ? " is-read" : " is-unread") +
                                    '" data-read="' + (n.read ? "1" : "0") +
                                    '" data-notif-id="' + n.id + '">' +
                                    '<div class="notif-icon">&#9679;</div>' +
                                    '<div class="notif-content"><p class="' + (n.read ? "" : "unread") +
                                    '">' + escapeText(msg) + '</p>' +
                                    '<span class="notif-meta">Event #' + n.id +
                                    (n.read ? " &middot; Read" : " &middot; Unread") + "</span></div>" +
                                    form + "</article>"
                                );
                            })
                            .join("");
                    } else if (unread > lastKnownCount) {
                        showToast("You have " + unread + " unread notification(s).");
                    }
                    lastKnownCount = unread;
                    lastMaxId = maxId;
                })
                .catch(() => {});
        };
        setInterval(pollNotifications, 15000);
    }

    // 7. Admin Live Search Filter
    const adminSearch = document.getElementById("admin-search");
    const adminList = document.getElementById("admin-list");
    if (adminSearch && adminList) {
        adminSearch.addEventListener("input", () => {
            const q = adminSearch.value.trim().toLowerCase();
            adminList.querySelectorAll(".admin-card").forEach((card) => {
                const hay = (card.getAttribute("data-search") || "").toLowerCase();
                card.style.display = hay.includes(q) ? "" : "none";
            });
        });
    }

    // 8. Animate SVG Health Rings on Load
    document.querySelectorAll(".ring-value[data-circ]").forEach((circle) => {
        const circ = parseFloat(circle.getAttribute("data-circ")) || 0;
        const score = parseFloat(circle.getAttribute("data-score")) || 0;
        const finalOffset = circ * (1 - score / 100);
        circle.style.strokeDashoffset = String(circ);
        requestAnimationFrame(() => {
            requestAnimationFrame(() => {
                circle.style.strokeDashoffset = String(finalOffset);
            });
        });
    });
})();
