#include "ui.h"

#include <algorithm>
#include <array>
#include <map>
#include <sstream>

#include "datetime.h"

namespace smartcar::ui {
namespace {

const BookingStatus kStatuses[] = {BookingStatus::PENDING, BookingStatus::CONFIRMED,
                                   BookingStatus::IN_SERVICE, BookingStatus::COMPLETED,
                                   BookingStatus::CANCELLED};

std::string formatNumber(int value) {
    const std::string s = std::to_string(value);
    if (value < 0) return s;
    std::string out;
    int count = 0;
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        if (count > 0 && count % 3 == 0) out += ',';
        out += *it;
        ++count;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string hidden(const std::string& name, const std::string& value) {
    return "<input type=\"hidden\" name=\"" + name + "\" value=\"" + escapeHtml(value) + "\">";
}

std::string postForm(const PageContext& context, const std::string& action,
                     const std::string& cls = "") {
    std::string form = "<form method=\"post\" action=\"" + action + "\"";
    if (!cls.empty()) form += " class=\"" + cls + "\"";
    form += ">\n";
    if (!context.csrfToken.empty()) form += hidden("csrf", context.csrfToken) + "\n";
    return form;
}

// Inline crisp SVG icons (zero external icon library dependency).
std::string iconLogo() {
    return "<svg viewBox=\"0 0 36 36\" width=\"32\" height=\"32\" aria-hidden=\"true\">"
           "<defs><linearGradient id=\"apLogo\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\">"
           "<stop offset=\"0%\" stop-color=\"#06b6d4\"/><stop offset=\"55%\" stop-color=\"#4f46e5\"/>"
           "<stop offset=\"100%\" stop-color=\"#ec4899\"/></linearGradient></defs>"
           "<rect width=\"36\" height=\"36\" rx=\"10\" fill=\"url(#apLogo)\"/>"
           "<path d=\"M7 22l3-7.5c.6-1.5 2-2.5 3.6-2.5h8.8c1.6 0 3 1 3.6 2.5L29 22\" "
           "fill=\"none\" stroke=\"#fff\" stroke-width=\"2.1\" stroke-linecap=\"round\"/>"
           "<path d=\"M6 22h24v3.5a1.5 1.5 0 0 1-1.5 1.5H27a1.5 1.5 0 0 1-1.5-1.5V24h-15v1.5"
           "A1.5 1.5 0 0 1 9 27H7.5A1.5 1.5 0 0 1 6 25.5V22z\" fill=\"#fff\" fill-opacity=\".92\"/>"
           "<path d=\"M12 18.5h3l1.4-2.8 2.2 4.6 1.7-2.8H24\" fill=\"none\" stroke=\"#06b6d4\" "
           "stroke-width=\"1.8\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/></svg>";
}

std::string iconSvg(const std::string& pathData, int size = 18) {
    return "<svg viewBox=\"0 0 24 24\" width=\"" + std::to_string(size) + "\" height=\"" +
           std::to_string(size) +
           "\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\" "
           "stroke-linecap=\"round\" stroke-linejoin=\"round\" aria-hidden=\"true\">" +
           pathData + "</svg>";
}

std::string iconCar(int size = 18) {
    return iconSvg("<path d=\"M5 17H3v-5l2-5h14l2 5v5h-2\"/>"
                   "<circle cx=\"7.5\" cy=\"17.5\" r=\"2.5\"/>"
                   "<circle cx=\"16.5\" cy=\"17.5\" r=\"2.5\"/>"
                   "<path d=\"M5 12h14\"/>",
                   size);
}

std::string iconCalendar(int size = 18) {
    return iconSvg("<rect x=\"3\" y=\"4\" width=\"18\" height=\"18\" rx=\"3\"/>"
                   "<path d=\"M16 2v4M8 2v4M3 10h18\"/>",
                   size);
}

std::string iconBell(int size = 18) {
    return iconSvg("<path d=\"M18 8a6 6 0 0 0-12 0c0 7-3 9-3 9h18s-3-2-3-9\"/>"
                   "<path d=\"M13.73 21a2 2 0 0 1-3.46 0\"/>",
                   size);
}

std::string iconShield(int size = 18) {
    return iconSvg("<path d=\"M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z\"/>"
                   "<path d=\"m9 12 2 2 4-4\"/>",
                   size);
}

std::string iconSpark(int size = 18) {
    return iconSvg("<path d=\"M12 3l1.9 5.8L20 11l-6.1 2.2L12 19l-1.9-5.8L4 11l6.1-2.2z\"/>",
                   size);
}

std::string iconLayers(int size = 18) {
    return iconSvg("<polygon points=\"12 2 2 7 12 12 22 7 12 2\"/>"
                   "<polyline points=\"2 17 12 22 22 17\"/>"
                   "<polyline points=\"2 12 12 17 22 12\"/>",
                   size);
}

std::string iconLogout(int size = 16) {
    return iconSvg("<path d=\"M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4\"/>"
                   "<polyline points=\"16 17 21 12 16 7\"/>"
                   "<line x1=\"21\" y1=\"12\" x2=\"9\" y2=\"12\"/>",
                   size);
}

std::string iconMic(int size = 18) {
    return iconSvg("<rect x=\"9\" y=\"2\" width=\"6\" height=\"12\" rx=\"3\"/>"
                   "<path d=\"M5 10a7 7 0 0 0 14 0M12 19v3M8 22h8\"/>",
                   size);
}

std::string iconPin(int size = 18) {
    return iconSvg("<path d=\"M21 10c0 7-9 13-9 13s-9-6-9-13a9 9 0 0 1 18 0z\"/>"
                   "<circle cx=\"12\" cy=\"10\" r=\"3\"/>",
                   size);
}

std::string iconGauge(int size = 18) {
    return iconSvg("<path d=\"M12 14l4-4\"/>"
                   "<path d=\"M3.34 19a10 10 0 1 1 17.32 0\"/>",
                   size);
}

std::string iconCheck(int size = 16) {
    return iconSvg("<polyline points=\"20 6 9 17 4 12\"/>", size);
}

std::string iconMoon(int size = 16) {
    return iconSvg("<path d=\"M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z\"/>", size);
}

std::string iconSun(int size = 16) {
    return iconSvg("<circle cx=\"12\" cy=\"12\" r=\"4\"/>"
                   "<path d=\"M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41"
                   "M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41\"/>",
                   size);
}

std::string iconWrench(int size = 18) {
    return iconSvg("<path d=\"M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77"
                   "a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91"
                   "a6 6 0 0 1 7.94-7.94l-3.76 3.76z\"/>",
                   size);
}

std::string iconClock(int size = 18) {
    return iconSvg("<circle cx=\"12\" cy=\"12\" r=\"10\"/>"
                   "<polyline points=\"12 6 12 12 16 14\"/>",
                   size);
}

std::string iconSearch(int size = 16) {
    return iconSvg("<circle cx=\"11\" cy=\"11\" r=\"8\"/>"
                   "<line x1=\"21\" y1=\"21\" x2=\"16.65\" y2=\"16.65\"/>",
                   size);
}

std::string iconArrowRight(int size = 16) {
    return iconSvg("<line x1=\"5\" y1=\"12\" x2=\"19\" y2=\"12\"/>"
                   "<polyline points=\"12 5 19 12 12 19\"/>",
                   size);
}

// Vibrant colour palette rotated per vehicle card for immediate visual distinction.
std::string carPaletteClass(int carId) {
    static const char* kPalettes[] = {"tone-indigo", "tone-cyan", "tone-emerald",
                                      "tone-rose",   "tone-amber"};
    const int idx = ((carId % 5) + 5) % 5;
    return kPalettes[idx];
}

std::string habitLabel(DrivingHabit habit) {
    switch (habit) {
        case DrivingHabit::CITY: return "City Stop-and-Go";
        case DrivingHabit::HIGHWAY: return "Highway Cruiser";
        case DrivingHabit::OFF_ROAD: return "Off-Road / Rugged";
        case DrivingHabit::AGGRESSIVE: return "Performance / Spirited";
        case DrivingHabit::NORMAL: return "Balanced Daily";
    }
    return toString(habit);
}

std::string urgencyLabel(const std::string& urgency) {
    if (urgency == "MAJOR") return "Major Milestone";
    if (urgency == "DUE_NOW") return "Service Due Now";
    if (urgency == "DUE_SOON") return "Due Soon";
    return "Healthy / Routine";
}

std::string urgencyClass(const std::string& urgency) {
    if (urgency == "MAJOR") return "urgency-major";
    if (urgency == "DUE_NOW") return "urgency-due";
    if (urgency == "DUE_SOON") return "urgency-soon";
    return "urgency-ok";
}

std::string healthColor(int score) {
    if (score >= 82) return "#10b981";
    if (score >= 65) return "#f59e0b";
    return "#f43f5e";
}

std::string statusColor(BookingStatus status) {
    switch (status) {
        case BookingStatus::PENDING: return "#f59e0b";
        case BookingStatus::CONFIRMED: return "#3b82f6";
        case BookingStatus::IN_SERVICE: return "#8b5cf6";
        case BookingStatus::COMPLETED: return "#10b981";
        case BookingStatus::CANCELLED: return "#f43f5e";
    }
    return "#64748b";
}

// SVG circular ring gauge showing vehicle AI health score (0..100).
std::string healthRingSvg(int score, int size = 104) {
    const double r = 38.0;
    const double circ = 2.0 * 3.14159265 * r;
    const double clamped = std::max(0, std::min(100, score));
    const double offset = circ * (1.0 - clamped / 100.0);
    const std::string color = healthColor(score);
    return "<div class=\"ring-gauge\" style=\"width:" + std::to_string(size) + "px;height:" +
           std::to_string(size) + "px\">"
           "<svg viewBox=\"0 0 96 96\" width=\"" +
           std::to_string(size) + "\" height=\"" + std::to_string(size) +
           "\"><circle cx=\"48\" cy=\"48\" r=\"38\" class=\"ring-track\"/>"
           "<circle cx=\"48\" cy=\"48\" r=\"38\" class=\"ring-value\" stroke=\"" +
           color + "\" stroke-dasharray=\"" + std::to_string(circ) + "\" stroke-dashoffset=\"" +
           std::to_string(offset) + "\" data-circ=\"" + std::to_string(circ) +
           "\" data-score=\"" + std::to_string(static_cast<int>(clamped)) + "\"/></svg>"
           "<div class=\"ring-label\"><strong style=\"color:" +
           color + "\">" + std::to_string(static_cast<int>(clamped)) +
           "</strong><span>Health</span></div></div>";
}

// SVG multi-segment donut chart for admin booking distribution.
std::string adminDonutChart(const std::map<BookingStatus, int>& counts, int total) {
    const double r = 46.0;
    const double circ = 2.0 * 3.14159265 * r;
    std::string circles = "<circle cx=\"64\" cy=\"64\" r=\"46\" fill=\"none\" "
                          "stroke=\"var(--border)\" stroke-width=\"16\"/>";
    double running = 0.0;
    if (total > 0) {
        for (BookingStatus status : kStatuses) {
            auto it = counts.find(status);
            const int count = it == counts.end() ? 0 : it->second;
            if (count == 0) continue;
            const double len = circ * (static_cast<double>(count) / total);
            circles += "<circle cx=\"64\" cy=\"64\" r=\"46\" fill=\"none\" stroke=\"" +
                       statusColor(status) + "\" stroke-width=\"16\" stroke-dasharray=\"" +
                       std::to_string(len) + " " + std::to_string(circ) +
                       "\" stroke-dashoffset=\"" + std::to_string(-running) +
                       "\" transform=\"rotate(-90 64 64)\"/>";
            running += len;
        }
    }

    std::string legend = "<div class=\"chart-legend\">";
    for (BookingStatus status : kStatuses) {
        auto it = counts.find(status);
        const int count = it == counts.end() ? 0 : it->second;
        const int pct = total > 0 ? static_cast<int>((count * 100.0 / total) + 0.5) : 0;
        legend += "<div class=\"legend-row\"><span class=\"legend-dot\" style=\"background:" +
                  statusColor(status) + "\"></span><span class=\"legend-name\">" +
                  toString(status) + "</span><span class=\"legend-bar\"><span style=\"width:" +
                  std::to_string(pct) + "%;background:" + statusColor(status) +
                  "\"></span></span><strong>" + std::to_string(count) + "</strong></div>";
    }
    legend += "</div>";

    return "<div class=\"donut-wrap\"><div class=\"donut-box\">"
           "<svg viewBox=\"0 0 128 128\" width=\"148\" height=\"148\" aria-label=\"Booking status chart\">" +
           circles +
           "</svg><div class=\"donut-center\"><strong>" + std::to_string(total) +
           "</strong><span>Total</span></div></div>" + legend + "</div>";
}

std::string googleMapsHead(const PageContext& context) {
    if (context.googleMapsApiKey.empty()) return "";
    return "  <script>window.AUTOPULSE_MAPS_KEY_SET = true;</script>\n"
           "  <script async defer src=\"https://maps.googleapis.com/maps/api/js?key=" +
           escapeHtml(context.googleMapsApiKey) +
           "&libraries=places&callback=initAutoPulseMap\"></script>\n";
}

std::string formatRating(double rating) {
    std::ostringstream ss;
    ss.precision(1);
    ss << std::fixed << rating;
    return ss.str();
}

std::string navLink(const std::string& href, const std::string& label, const std::string& icon,
                    const std::string& activePath, const std::string& badgeHtml = "") {
    const bool active = activePath == href ||
                        (href == "/cars" && activePath == "/recommendation") ||
                        (href == "/cars" && activePath == "/book");
    return "<a href=\"" + href + "\" class=\"nav-pill" + (active ? " active" : "") + "\">" +
           icon + "<span>" + label + "</span>" + badgeHtml + "</a>";
}

std::string page(const PageContext& context, const std::string& title, const std::string& body,
                 const std::string& head = "", bool wideHero = false) {
    std::string header;
    if (context.signedIn) {
        std::string notifBadge;
        if (context.unreadCount > 0) {
            notifBadge = "<span class=\"nav-badge\" id=\"nav-unread-badge\">" +
                         std::to_string(context.unreadCount) + "</span>";
        } else {
            notifBadge = "<span class=\"nav-badge hidden\" id=\"nav-unread-badge\">0</span>";
        }
        header =
            "<header class=\"topbar\">\n"
            "  <div class=\"topbar-inner\">\n"
            "    <a class=\"brand\" href=\"/cars\">" +
            iconLogo() +
            "<span class=\"brand-text\">AutoPulse <em class=\"brand-ai\">AI</em></span></a>\n"
            "    <nav class=\"nav-links\" aria-label=\"Primary\">\n" +
            navLink("/cars", "My Garage", iconCar(16), context.activePath) +
            navLink("/centers", "Centers Map", iconPin(16), context.activePath) +
            navLink("/bookings", "Bookings", iconCalendar(16), context.activePath) +
            navLink("/notifications", "Alerts", iconBell(16), context.activePath, notifBadge) +
            (context.admin ? navLink("/admin", "Admin", iconShield(16), context.activePath) : "") +
            navLink("/architecture", "Architecture", iconLayers(16), context.activePath) +
            "    </nav>\n"
            "    <div class=\"topbar-actions\">\n"
            "      <button type=\"button\" class=\"icon-btn\" id=\"theme-toggle\" "
            "title=\"Toggle dark/light theme\" aria-label=\"Toggle theme\">" +
            iconMoon(16) + iconSun(16) +
            "</button>\n" +
            (!context.userName.empty()
                 ? "<span class=\"user-chip" + std::string(context.admin ? " is-admin" : "") +
                       "\">" + escapeHtml(context.userName) +
                       (context.admin ? " <em>ADMIN</em>" : "") + "</span>\n"
                 : "") +
            postForm(context, "/logout", "inline-form") +
            "<button type=\"submit\" class=\"btn-ghost-sm\">" + iconLogout(15) +
            "<span>Log out</span></button></form>\n"
            "    </div>\n"
            "  </div>\n"
            "</header>\n";
    } else {
        header =
            "<header class=\"topbar\">\n"
            "  <div class=\"topbar-inner\">\n"
            "    <a class=\"brand\" href=\"/\">" +
            iconLogo() +
            "<span class=\"brand-text\">AutoPulse <em class=\"brand-ai\">AI</em></span></a>\n"
            "    <nav class=\"nav-links\">\n" +
            navLink("/", "Sign In", iconCar(16), context.activePath) +
            navLink("/centers", "Centers Map", iconPin(16), context.activePath) +
            navLink("/architecture", "Architecture", iconLayers(16), context.activePath) +
            "    </nav>\n"
            "    <div class=\"topbar-actions\">\n"
            "      <button type=\"button\" class=\"icon-btn\" id=\"theme-toggle\" "
            "title=\"Toggle dark/light theme\" aria-label=\"Toggle theme\">" +
            iconMoon(16) + iconSun(16) + "</button>\n"
            "    </div>\n"
            "  </div>\n"
            "</header>\n";
    }

    const std::string shellClass = wideHero ? "shell shell-wide" : "shell";
    return "<!DOCTYPE html>\n<html lang=\"en\" data-theme=\"light\">\n<head>\n"
           "  <meta charset=\"utf-8\">\n"
           "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n" +
           head +
           "  <title>" + escapeHtml(title) + " &middot; AutoPulse AI</title>\n"
           "  <link rel=\"stylesheet\" href=\"/style.css\">\n"
           "</head>\n<body>\n"
           "<div class=\"aurora-bg\" aria-hidden=\"true\">"
           "<span class=\"blob b1\"></span><span class=\"blob b2\"></span>"
           "<span class=\"blob b3\"></span></div>\n" +
           header + "<main class=\"" + shellClass + "\">\n" + body +
           "</main>\n"
           "<footer class=\"footer\">\n"
           "  <div class=\"footer-inner\">\n"
           "    <span>AutoPulse AI &middot; Smart Car Service Booking System</span>\n"
           "    <span class=\"footer-meta\">Clean Layered C++17 &middot; Sprint 2 &middot; "
           "<a href=\"/architecture\">View Architecture</a> &middot; "
           "<a href=\"/api/health\">Health API</a></span>\n"
           "  </div>\n"
           "</footer>\n"
           "<div id=\"toast-root\" class=\"toast-root\" aria-live=\"polite\"></div>\n"
           "<script src=\"/app.js\" defer></script>\n"
           "</body>\n</html>\n";
}

std::string notice(const std::string& message, const std::string& kind = "info") {
    if (message.empty()) return "";
    return "<div class=\"notice notice-" + kind + "\">" + iconSpark(18) + "<span>" +
           escapeHtml(message) + "</span></div>\n";
}

std::string field(const std::string& label, const std::string& name, const std::string& type,
                  const std::string& extra = "", const std::string& placeholder = "") {
    return "  <label class=\"field\"><span>" + label + "</span><input type=\"" + type +
           "\" name=\"" + name + "\" required " +
           (placeholder.empty() ? "" : "placeholder=\"" + escapeHtml(placeholder) + "\" ") +
           extra + "></label>\n";
}

std::string button(const std::string& text, const std::string& cls = "btn-primary") {
    return "<button type=\"submit\" class=\"btn " + cls + "\">" + text + "</button>\n";
}

std::string badge(BookingStatus status) {
    return "<span class=\"badge " + toString(status) + "\"><span class=\"dot\"></span>" +
           toString(status) + "</span>";
}

std::string dateForm(int carId, const std::string& date, const std::string& minDate) {
    return "<form method=\"get\" action=\"/book\" class=\"date-picker-form\" id=\"book-date-form\">\n" +
           hidden("car_id", std::to_string(carId)) + "\n" +
           field("Select service date", "date", "date",
                 (minDate.empty() ? "" : "min=\"" + escapeHtml(minDate) + "\" ") +
                     "value=\"" + escapeHtml(date) + "\" id=\"service-date-input\"") +
           "<div class=\"quick-dates\" aria-label=\"Quick dates\">\n"
           "  <button type=\"button\" class=\"chip-btn\" data-offset=\"0\">Today</button>\n"
           "  <button type=\"button\" class=\"chip-btn\" data-offset=\"1\">Tomorrow</button>\n"
           "  <button type=\"button\" class=\"chip-btn\" data-offset=\"3\">+3 Days</button>\n"
           "  <button type=\"button\" class=\"chip-btn\" data-offset=\"7\">+1 Week</button>\n"
           "</div>\n" +
           button(iconCalendar(16) + "<span>Check available time slots</span>", "btn-gradient") +
           "</form>\n";
}

std::string statTile(const std::string& tone, const std::string& icon, const std::string& value,
                     const std::string& label) {
    return "<div class=\"stat-tile " + tone + "\"><div class=\"stat-icon\">" + icon +
           "</div><div class=\"stat-body\"><strong>" + escapeHtml(value) + "</strong><span>" +
           escapeHtml(label) + "</span></div></div>\n";
}

std::string statusStepper(BookingStatus status) {
    if (status == BookingStatus::CANCELLED) {
        return "<div class=\"stepper stepper-cancelled\"><span>Booking was cancelled</span></div>\n";
    }
    int activeIdx = 0;
    if (status == BookingStatus::CONFIRMED) activeIdx = 1;
    else if (status == BookingStatus::IN_SERVICE) activeIdx = 2;
    else if (status == BookingStatus::COMPLETED) activeIdx = 3;

    const char* labels[] = {"Pending", "Confirmed", "In Service", "Completed"};
    std::string out = "<div class=\"stepper\" role=\"list\" aria-label=\"Service progress\">\n";
    for (int i = 0; i < 4; ++i) {
        const std::string cls =
            i < activeIdx ? "step done" : (i == activeIdx ? "step current" : "step");
        out += "  <div class=\"" + cls + "\"><span class=\"step-dot\">" +
               (i < activeIdx ? iconCheck(12) : std::to_string(i + 1)) +
               "</span><span class=\"step-label\">" + labels[i] + "</span></div>\n";
    }
    out += "</div>\n";
    return out;
}

}  // namespace

std::string escapeHtml(const std::string& text) {
    std::string out;
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

std::string renderAuthPage(const std::string& message) {
    const PageContext guest;
    std::string body =
        "<section class=\"auth-grid\">\n"
        "  <div class=\"auth-hero\">\n"
        "    <span class=\"eyebrow\">" + iconSpark(14) + " Agile Scrum &middot; AI-Powered Mobility</span>\n"
        "    <h1>Smart Car Care,<br><span class=\"grad-text\">Colourful &amp; Predictive.</span></h1>\n"
        "    <p class=\"hero-copy\">Manage your garage, get personalized AI maintenance "
        "recommendations based on mileage and driving habits, locate nearby service bays, "
        "and receive real-time booking alerts in one modern platform.</p>\n"
        "    <div class=\"feature-pills\">\n"
        "      <div class=\"feat-card fc-cyan\">" + iconSpark(20) +
        "<div><strong>AI Predictive Diagnostics</strong><span>Oil, brake, tyre &amp; battery wear scores</span></div></div>\n"
        "      <div class=\"feat-card fc-violet\">" + iconCalendar(20) +
        "<div><strong>Smart Bay Scheduling</strong><span>Live slot counts, voice booking &amp; reminders</span></div></div>\n"
        "      <div class=\"feat-card fc-emerald\">" + iconPin(20) +
        "<div><strong>GPS Center Locator</strong><span>Find nearest certified workshop in seconds</span></div></div>\n"
        "    </div>\n"
        "    <div class=\"hero-preview\">\n"
        "      <div class=\"preview-head\"><span class=\"live-dot\"></span> Live Telemetry Snapshot</div>\n"
        "      <div class=\"preview-metrics\">\n"
        "        <div><strong>94%</strong><span>Health Score</span></div>\n"
        "        <div><strong>4 Slots</strong><span>Daily Capacity</span></div>\n"
        "        <div><strong>&lt; 5ms</strong><span>C++17 API</span></div>\n"
        "      </div>\n"
        "    </div>\n"
        "  </div>\n"
        "  <div class=\"auth-panel glass-card\">\n" +
        notice(message, "success") +
        "    <div class=\"tab-switch\" role=\"tablist\">\n"
        "      <button type=\"button\" class=\"tab-btn active\" data-tab=\"login-panel\">Sign In</button>\n"
        "      <button type=\"button\" class=\"tab-btn\" data-tab=\"signup-panel\">Create Account</button>\n"
        "    </div>\n"
        "    <div class=\"tab-panel active\" id=\"login-panel\">\n"
        "      <h2>Welcome back</h2>\n"
        "      <p class=\"sub\">Enter your credentials to access your garage dashboard.</p>\n" +
        postForm(guest, "/login") +
        field("Email address", "email", "email", "", "driver@example.com") +
        "      <label class=\"field\"><span>Password</span><div class=\"pw-wrap\">"
        "<input type=\"password\" name=\"password\" required placeholder=\"Your password\">"
        "<button type=\"button\" class=\"pw-toggle\" aria-label=\"Show password\">Show</button>"
        "</div></label>\n" +
        button("<span>Sign in to Garage</span>" + iconArrowRight(16), "btn-gradient") +
        "      </form>\n"
        "    </div>\n"
        "    <div class=\"tab-panel\" id=\"signup-panel\">\n"
        "      <h2>Create your account</h2>\n"
        "      <p class=\"sub\">Start tracking your vehicles with AI service intelligence.</p>\n" +
        postForm(guest, "/register") +
        field("Full name", "name", "text", "", "Alex Rivera") +
        field("Email address", "email", "email", "", "alex@example.com") +
        "      <label class=\"field\"><span>Password (8+ characters)</span><div class=\"pw-wrap\">"
        "<input type=\"password\" name=\"password\" required minlength=\"8\" maxlength=\"128\" "
        "placeholder=\"Choose a strong password\">"
        "<button type=\"button\" class=\"pw-toggle\" aria-label=\"Show password\">Show</button>"
        "</div></label>\n" +
        button("<span>Create free account</span>" + iconSpark(16), "btn-gradient-alt") +
        "      </form>\n"
        "    </div>\n"
        "    <div class=\"auth-footnote\">\n"
        "      <a href=\"/architecture\">Explore Modern Technology Architecture &rarr;</a>\n"
        "    </div>\n"
        "  </div>\n"
        "</section>\n";
    return page(guest, "Welcome", body, "", true);
}

std::string renderCarProfilePage(const PageContext& context, const std::vector<CarProfile>& cars,
                                 const std::string& message,
                                 const std::vector<ServiceInsight>& insights) {
    int totalKm = 0;
    int dueCount = 0;
    int avgHealth = 0;
    for (std::size_t i = 0; i < cars.size(); ++i) {
        totalKm += cars[i].mileageKm;
        if (i < insights.size()) {
            avgHealth += insights[i].healthScore;
            if (insights[i].urgency != "ROUTINE") ++dueCount;
        }
    }
    const std::string avgHealthStr =
        cars.empty() || insights.empty() ? "—" : std::to_string(avgHealth / static_cast<int>(cars.size())) + "%";

    std::string hero =
        "<section class=\"hero-banner hero-indigo\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconCar(14) + " Personal Fleet Command</span>\n"
        "    <h1>My Garage &amp; Car Profiles</h1>\n"
        "    <p>Track odometer mileage, driving style, and live AI maintenance readiness across all your vehicles.</p>\n"
        "  </div>\n"
        "  <a href=\"#add-car-section\" class=\"btn btn-glass\">+ Add New Vehicle</a>\n"
        "</section>\n"
        "<section class=\"stats-grid\">\n" +
        statTile("tone-indigo", iconCar(22), std::to_string(cars.size()), "Registered Vehicles") +
        statTile("tone-cyan", iconGauge(22), formatNumber(totalKm) + " km", "Combined Mileage") +
        statTile("tone-emerald", iconSpark(22), avgHealthStr, "Avg. AI Health Score") +
        statTile("tone-amber", iconWrench(22), std::to_string(dueCount), "Attention Recommended") +
        "</section>\n";

    std::string list = "<div class=\"section-head\"><h2>Your Vehicles</h2>"
                       "<span class=\"pill-muted\">" + std::to_string(cars.size()) +
                       " total</span></div>\n";
    if (cars.empty()) {
        list += "<div class=\"empty-state glass-card\">" + iconCar(42) +
                "<h3>Your garage is empty</h3>"
                "<p>Add your first car using the panel to unlock AI-powered service recommendations and predictive wear alerts.</p></div>\n";
    } else {
        list += "<div class=\"car-grid\">\n";
        for (std::size_t i = 0; i < cars.size(); ++i) {
            const CarProfile& c = cars[i];
            const std::string id = std::to_string(c.id);
            const std::string tone = carPaletteClass(c.id);
            const bool hasInsight = i < insights.size();
            const int health = hasInsight ? insights[i].healthScore : 90;
            const std::string urg = hasInsight ? insights[i].urgency : "ROUTINE";
            const int sinceKm = hasInsight ? insights[i].sinceLastServiceKm : 0;
            const int intervalKm = hasInsight ? insights[i].intervalKm : 10000;
            const int pct = intervalKm > 0 ? std::min(100, (sinceKm * 100) / intervalKm) : 0;
            const std::string pkg =
                hasInsight ? insights[i].recommendation.servicePackage : "Service Check";

            list += "<article class=\"car-card glass-card " + tone + "\">\n"
                    "  <div class=\"car-card-top\">\n"
                    "    <div class=\"plate-badge\">" + escapeHtml(c.plateNumber) + "</div>\n"
                    "    <span class=\"urgency-pill " + urgencyClass(urg) + "\">" +
                    urgencyLabel(urg) + "</span>\n"
                    "  </div>\n"
                    "  <div class=\"car-main\">\n"
                    "    <div class=\"car-avatar\">" + iconCar(30) + "</div>\n"
                    "    <div class=\"car-info\">\n"
                    "      <h3>" + escapeHtml(c.make) + " " + escapeHtml(c.model) + "</h3>\n"
                    "      <div class=\"car-meta\"><span>" + std::to_string(c.year) +
                    "</span><span>&bull;</span><span>" + formatNumber(c.mileageKm) +
                    " km</span></div>\n"
                    "      <span class=\"habit-chip habit-" + toString(c.habit) + "\">" +
                    escapeHtml(habitLabel(c.habit)) + "</span>\n"
                    "    </div>\n"
                    "    <div class=\"car-score\" style=\"color:" + healthColor(health) + "\">"
                    "<strong>" + std::to_string(health) + "</strong><span>AI</span></div>\n"
                    "  </div>\n"
                    "  <div class=\"wear-track-wrap\">\n"
                    "    <div class=\"wear-track-label\"><span>Service cycle (" +
                    formatNumber(sinceKm) + " / " + formatNumber(intervalKm) +
                    " km)</span><strong>" + std::to_string(pct) + "%</strong></div>\n"
                    "    <div class=\"progress-track\"><div class=\"progress-fill\" style=\"width:" +
                    std::to_string(pct) + "%;background:" + healthColor(health) +
                    "\"></div></div>\n"
                    "    <p class=\"car-next-pkg\">" + iconSpark(14) + " Recommended: <strong>" +
                    escapeHtml(pkg) + "</strong></p>\n"
                    "  </div>\n"
                    "  <a class=\"btn btn-gradient btn-block\" href=\"/recommendation?car_id=" + id +
                    "\">" + iconSpark(16) + "<span>AI Insight &amp; Book Service</span>" +
                    iconArrowRight(15) + "</a>\n" +
                    postForm(context, "/cars/mileage", "mileage-form") + hidden("car_id", id) +
                    "\n    <input type=\"number\" name=\"mileage\" required min=\"" +
                    std::to_string(c.mileageKm) +
                    "\" max=\"2000000\" placeholder=\"New km (min " +
                    std::to_string(c.mileageKm) + ")\">\n"
                    "    <button type=\"submit\" class=\"btn btn-soft\">Update km</button>\n"
                    "  </form>\n"
                    "</article>\n";
        }
        list += "</div>\n";
    }

    std::string add =
        "<aside class=\"glass-card add-car-card\" id=\"add-car-section\">\n"
        "  <div class=\"card-title-row\"><span class=\"title-icon tone-cyan\">" + iconCar(18) +
        "</span><div><h2>Add a Vehicle</h2><p class=\"sub\">Register a car to unlock tailored AI diagnostics.</p></div></div>\n" +
        postForm(context, "/cars") +
        field("Plate number", "plate", "text", "maxlength=\"15\"", "ABC-1234") +
        "  <div class=\"form-row\">\n" +
        field("Make", "make", "text", "maxlength=\"40\"", "Toyota") +
        field("Model", "model", "text", "maxlength=\"40\"", "Corolla") +
        "  </div>\n"
        "  <div class=\"form-row\">\n" +
        field("Year", "year", "number", "min=\"1950\" max=\"2100\"", "2022") +
        field("Mileage (km)", "mileage", "number", "min=\"0\" max=\"2000000\"", "32000") +
        "  </div>\n"
        "  <label class=\"field\"><span>Driving habit</span><select name=\"habit\">\n";
    for (auto habit : {DrivingHabit::NORMAL, DrivingHabit::CITY, DrivingHabit::HIGHWAY,
                       DrivingHabit::OFF_ROAD, DrivingHabit::AGGRESSIVE}) {
        add += "    <option value=\"" + toString(habit) + "\">" + escapeHtml(habitLabel(habit)) +
               " (" + toString(habit) + ")</option>\n";
    }
    add += "  </select></label>\n" +
           button(iconSpark(16) + "<span>Save Vehicle to Garage</span>", "btn-gradient-alt") +
           "</form>\n</aside>\n";

    std::string layout = hero + notice(message) +
                         "<div class=\"garage-layout\"><div class=\"garage-main\">" + list +
                         "</div>" + add + "</div>\n";
    return page(context, "Car Profile", layout, "", true);
}

std::string renderRecommendationPage(const PageContext& context, const CarProfile& car,
                                     const Recommendation& recommendation,
                                     const std::string& today,
                                     const std::optional<ServiceInsight>& insightOpt) {
    ServiceInsight fallback;
    fallback.recommendation = recommendation;
    const ServiceInsight insight = insightOpt ? *insightOpt : fallback;
    const std::string urgCls = urgencyClass(insight.urgency);

    std::string hero =
        "<a href=\"/cars\" class=\"back-link\">&larr; Back to My Garage</a>\n"
        "<section class=\"ai-hero-card " + urgCls + "\">\n"
        "  <div class=\"ai-hero-content\">\n"
        "    <span class=\"eyebrow\">" + iconSpark(14) + " AI Service Recommendation Engine</span>\n"
        "    <div class=\"ai-car-line\"><span class=\"plate-badge\">" +
        escapeHtml(car.plateNumber) + "</span><span>" + escapeHtml(car.make) + " " +
        escapeHtml(car.model) + " &middot; " + std::to_string(car.year) + " &middot; " +
        formatNumber(car.mileageKm) + " km &middot; " + escapeHtml(habitLabel(car.habit)) +
        "</span></div>\n"
        "    <h2>" + escapeHtml(recommendation.servicePackage) + "</h2>\n"
        "    <p class=\"ai-reason\">" + escapeHtml(recommendation.reason) + "</p>\n"
        "    <div class=\"ai-chips\">\n"
        "      <span class=\"meta-chip\">" + iconClock(14) + " Est. Duration: <strong>" +
        escapeHtml(insight.estimatedDuration) + "</strong></span>\n"
        "      <span class=\"meta-chip\">" + iconWrench(14) + " Est. Range: <strong>" +
        escapeHtml(insight.estimatedCost) + "</strong></span>\n"
        "      <span class=\"meta-chip\">" + iconGauge(14) + " Next Due In: <strong>" +
        formatNumber(insight.nextServiceInKm) + " km</strong></span>\n"
        "    </div>\n"
        "  </div>\n"
        "  <div class=\"ai-hero-gauge\">" +
        healthRingSvg(insight.healthScore, 118) +
        "<span class=\"urgency-pill " + urgCls + "\">" + urgencyLabel(insight.urgency) +
        "</span></div>\n"
        "</section>\n";

    std::string alertsHtml;
    if (!insight.alerts.empty()) {
        alertsHtml = "<section class=\"glass-card\">\n"
                     "  <div class=\"card-title-row\"><span class=\"title-icon tone-rose\">" +
                     iconGauge(18) +
                     "</span><div><h2>Predictive Maintenance Alerts</h2>"
                     "<p class=\"sub\">Component wear projection based on mileage, vehicle age, and driving pattern.</p></div></div>\n"
                     "  <div class=\"alerts-grid\">\n";
        for (const PredictiveAlert& a : insight.alerts) {
            const std::string sevCls = a.severity == "ALERT" ? "sev-alert"
                                     : a.severity == "WATCH" ? "sev-watch"
                                                             : "sev-good";
            const std::string barColor = a.severity == "ALERT" ? "#f43f5e"
                                       : a.severity == "WATCH" ? "#f59e0b"
                                                               : "#10b981";
            alertsHtml += "    <div class=\"alert-card " + sevCls + "\">\n"
                          "      <div class=\"alert-top\"><strong>" + escapeHtml(a.component) +
                          "</strong><span class=\"sev-pill\">" + escapeHtml(a.severity) +
                          "</span></div>\n"
                          "      <div class=\"progress-track\"><div class=\"progress-fill\" "
                          "style=\"width:" + std::to_string(a.wearPercent) + "%;background:" +
                          barColor + "\"></div></div>\n"
                          "      <div class=\"alert-meta\"><span>Estimated wear</span><strong>" +
                          std::to_string(a.wearPercent) + "%</strong></div>\n"
                          "      <p>" + escapeHtml(a.message) + "</p>\n"
                          "    </div>\n";
        }
        alertsHtml += "  </div>\n</section>\n";
    }

    std::string bookingPanel =
        "<section class=\"glass-card\">\n"
        "  <div class=\"card-title-row\"><span class=\"title-icon tone-cyan\">" +
        iconCalendar(18) +
        "</span><div><h2>Schedule Your Service</h2>"
        "<p class=\"sub\">Pick a date or use voice booking to jump right to open bays.</p></div></div>\n" +
        dateForm(car.id, today, today) +
        "  <div class=\"voice-box\">\n"
        "    <button type=\"button\" class=\"btn btn-voice\" id=\"voice-book-btn\" "
        "data-car-id=\"" + std::to_string(car.id) + "\" data-today=\"" + escapeHtml(today) + "\">" +
        iconMic(16) + "<span>Voice Booking Assistant</span></button>\n"
        "    <p class=\"voice-hint\" id=\"voice-status\">Try saying: &ldquo;Book tomorrow&rdquo; or &ldquo;Book in 3 days&rdquo;.</p>\n"
        "  </div>\n"
        "</section>\n";

    const bool hasKey = !context.googleMapsApiKey.empty();
    std::string gpsPanel =
        "<section class=\"glass-card\">\n"
        "  <div class=\"card-title-row\"><span class=\"title-icon tone-emerald\">" +
        iconPin(18) +
        "</span><div><h2>Nearby Service Centers (Google Maps)</h2>"
        "<p class=\"sub\">" +
        std::string(hasKey ? "Live Google Maps JavaScript API with custom pins &amp; routing."
                           : "Embedded Google Maps preview — click any center to focus the map.") +
        "</p></div>"
        "<div class=\"map-card-actions\">"
        "<button type=\"button\" class=\"btn btn-soft-sm\" id=\"locate-gps-btn\">" +
        iconPin(14) + "<span>Use My GPS</span></button>"
        "<a href=\"/centers\" class=\"btn btn-soft-sm\">Full Map</a></div></div>\n"
        "  <div class=\"map-shell map-compact\" id=\"autopulse-map\" data-mode=\"" +
        std::string(hasKey ? "sdk" : "embed") + "\" data-default-lat=\"6.9271\" data-default-lon=\"79.8612\">\n" +
        (hasKey ? ""
                : "    <iframe id=\"google-maps-iframe\" title=\"AutoPulse Service Centers on Google Maps\" "
                  "loading=\"lazy\" referrerpolicy=\"no-referrer-when-downgrade\" "
                  "src=\"https://www.google.com/maps?q=6.9271,79.8612(AutoPulse+Central+Hub)&amp;z=13&amp;output=embed\"></iframe>\n") +
        "  </div>\n"
        "  <div class=\"centers-list\" id=\"gps-centers-list\">\n"
        "    <div class=\"center-item is-selected\" role=\"button\" tabindex=\"0\" data-id=\"1\" "
        "data-name=\"AutoPulse Central Hub\" data-address=\"42 Downtown Service Corridor, Colombo 02\" "
        "data-lat=\"6.9271\" data-lon=\"79.8612\">"
        "<div><strong>AutoPulse Central Hub</strong><span>Downtown Service Corridor &middot; 4 Express Bays</span></div>"
        "<span class=\"dist-pill\">1.8 km</span></div>\n"
        "    <div class=\"center-item\" role=\"button\" tabindex=\"0\" data-id=\"2\" "
        "data-name=\"AutoPulse Coastal Care\" data-address=\"18 Marine Drive Tech Plaza, Colombo 04\" "
        "data-lat=\"6.8915\" data-lon=\"79.8586\">"
        "<div><strong>AutoPulse Coastal Care</strong><span>Marine Drive Tech Plaza &middot; EV &amp; Hybrid Ready</span></div>"
        "<span class=\"dist-pill\">4.2 km</span></div>\n"
        "    <div class=\"center-item\" role=\"button\" tabindex=\"0\" data-id=\"3\" "
        "data-name=\"AutoPulse East Diagnostics\" data-address=\"105 Metro Ring Road, Rajagiriya\" "
        "data-lat=\"6.9120\" data-lon=\"79.9150\">"
        "<div><strong>AutoPulse East Diagnostics</strong><span>Metro Ring Road &middot; Wheel &amp; Suspension Lab</span></div>"
        "<span class=\"dist-pill\">6.7 km</span></div>\n"
        "  </div>\n"
        "</section>\n";

    return page(context, "Service Recommendation",
                hero + "<div class=\"two-col-wide\"><div class=\"col-stack\">" + alertsHtml +
                    gpsPanel + "</div><div class=\"col-stack\">" + bookingPanel + "</div></div>\n",
                googleMapsHead(context), true);
}

std::string renderSlotPage(const PageContext& context, const CarProfile& car,
                           const Recommendation& recommendation, const std::string& date,
                           const std::vector<SlotAvailability>& slots,
                           const std::string& minDate) {
    std::string body =
        "<a href=\"/recommendation?car_id=" + std::to_string(car.id) +
        "\" class=\"back-link\">&larr; Back to AI Recommendation</a>\n"
        "<section class=\"hero-banner hero-cyan\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconCalendar(14) + " Step 2 of 2 &middot; Bay Reservation</span>\n"
        "    <h1>Choose a Time Slot</h1>\n"
        "    <p>" + escapeHtml(car.plateNumber) + " &middot; " + escapeHtml(car.make) + " " +
        escapeHtml(car.model) + " &middot; <strong>" + escapeHtml(recommendation.servicePackage) +
        "</strong></p>\n"
        "  </div>\n"
        "  <div class=\"date-hero-badge\"><span>Selected Date</span><strong>" +
        escapeHtml(date) + "</strong></div>\n"
        "</section>\n";

    std::string form =
        "<section class=\"glass-card\">\n"
        "  <div class=\"card-title-row\"><span class=\"title-icon tone-violet\">" +
        iconClock(18) +
        "</span><div><h2>Live Bay Availability</h2>"
        "<p class=\"sub\">Each 2-hour window supports 2 dedicated service bays.</p></div></div>\n" +
        postForm(context, "/bookings", "slot-booking-form") +
        hidden("car_id", std::to_string(car.id)) + hidden("date", date) + "\n"
        "  <div class=\"slots-grid\">\n";

    bool any = false;
    for (const SlotAvailability& slot : slots) {
        const bool free = slot.remaining > 0;
        any = any || free;
        const int fillPct = ((2 - std::min(2, slot.remaining)) * 100) / 2;
        const std::string stateCls =
            !free ? "slot-full" : (slot.remaining == 1 ? "slot-low" : "slot-open");
        const std::string barColor =
            !free ? "#f43f5e" : (slot.remaining == 1 ? "#f59e0b" : "#10b981");
        form += "    <label class=\"slot-card " + stateCls + "\">\n"
                "      <input type=\"radio\" name=\"slot\" value=\"" + slot.time + "\" required" +
                (free ? "" : " disabled") + ">\n"
                "      <div class=\"slot-card-inner\">\n"
                "        <div class=\"slot-head\"><span class=\"slot-time\">" + slot.time +
                "</span><span class=\"slot-state\">" +
                (free ? "Available" : "Full") + "</span></div>\n"
                "        <div class=\"slot-cap\">" + slot.time + " (" +
                (free ? std::to_string(slot.remaining) + " left" : "unavailable") + ")</div>\n"
                "        <div class=\"progress-track\"><div class=\"progress-fill\" style=\"width:" +
                std::to_string(fillPct) + "%;background:" + barColor + "\"></div></div>\n"
                "      </div>\n"
                "    </label>\n";
    }
    form += "  </div>\n";
    form += any ? button(iconCheck(16) + "<span>Confirm Booking Reservation</span>",
                         "btn-gradient btn-lg")
                : "<div class=\"notice notice-warn\"><span>No bays remaining on this date. Pick another day on the right.</span></div>\n";
    form += "</form>\n</section>\n";

    std::string side =
        "<aside class=\"col-stack\">\n"
        "  <div class=\"glass-card\">\n"
        "    <h3>Booking Summary</h3>\n"
        "    <dl class=\"summary-dl\">\n"
        "      <dt>Vehicle</dt><dd>" + escapeHtml(car.make) + " " + escapeHtml(car.model) +
        " (" + escapeHtml(car.plateNumber) + ")</dd>\n"
        "      <dt>Package</dt><dd>" + escapeHtml(recommendation.servicePackage) + "</dd>\n"
        "      <dt>Date</dt><dd>" + escapeHtml(date) + "</dd>\n"
        "      <dt>Reminder</dt><dd>Auto-sent 1 day before</dd>\n"
        "    </dl>\n"
        "  </div>\n"
        "  <div class=\"glass-card\">\n"
        "    <h3>Try Another Date</h3>\n" +
        dateForm(car.id, date, minDate) +
        "  </div>\n"
        "</aside>\n";

    return page(context, "Choose a Time Slot",
                body + "<div class=\"two-col-wide\">" + form + side + "</div>\n", "", true);
}

std::string renderBookingsPage(const PageContext& context, const std::vector<Booking>& bookings,
                               const std::vector<CarProfile>& cars) {
    std::map<int, CarProfile> carMap;
    for (const CarProfile& c : cars) carMap[c.id] = c;

    int activeCount = 0;
    int completedCount = 0;
    int cancelledCount = 0;
    for (const Booking& b : bookings) {
        if (b.status == BookingStatus::COMPLETED) ++completedCount;
        else if (b.status == BookingStatus::CANCELLED) ++cancelledCount;
        else ++activeCount;
    }

    std::string body =
        "<section class=\"hero-banner hero-emerald\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconCalendar(14) + " Appointment Tracker</span>\n"
        "    <h1>My Bookings</h1>\n"
        "    <p>Follow every service appointment step by step from confirmation to completion.</p>\n"
        "  </div>\n"
        "  <a href=\"/cars\" class=\"btn btn-glass\">+ Book Another Service</a>\n"
        "</section>\n"
        "<section class=\"stats-grid\">\n" +
        statTile("tone-indigo", iconCalendar(22), std::to_string(bookings.size()), "Total Bookings") +
        statTile("tone-cyan", iconClock(22), std::to_string(activeCount), "Active / Upcoming") +
        statTile("tone-emerald", iconCheck(22), std::to_string(completedCount), "Completed") +
        statTile("tone-rose", iconWrench(22), std::to_string(cancelledCount), "Cancelled") +
        "</section>\n";

    if (bookings.empty()) {
        body += "<div class=\"empty-state glass-card\">" + iconCalendar(42) +
                "<h3>No bookings yet</h3>"
                "<p>Head to your garage, review your car's AI recommendation, and reserve your first bay.</p>"
                "<a href=\"/cars\" class=\"btn btn-gradient\">Go to My Garage</a></div>\n";
    } else {
        body += "<div class=\"bookings-list\">\n";
        for (const Booking& b : bookings) {
            std::string carText = "Vehicle #" + std::to_string(b.carId);
            std::string plateBadge;
            if (auto it = carMap.find(b.carId); it != carMap.end()) {
                carText = it->second.make + " " + it->second.model;
                plateBadge = "<span class=\"plate-badge sm\">" +
                             escapeHtml(it->second.plateNumber) + "</span>";
            }
            body += "<article class=\"booking-card glass-card status-edge-" + toString(b.status) +
                    "\">\n"
                    "  <div class=\"booking-top\">\n"
                    "    <div class=\"booking-id-block\">\n"
                    "      <span class=\"bk-num\">#" + std::to_string(b.id) + "</span>" +
                    badge(b.status) + plateBadge + "\n"
                    "    </div>\n"
                    "    <div class=\"booking-when\">" + iconCalendar(15) + "<strong>" +
                    escapeHtml(b.date) + "</strong><span>" + escapeHtml(b.slot) + "</span></div>\n"
                    "  </div>\n"
                    "  <h3 class=\"booking-pkg\">" + escapeHtml(b.servicePackage) + "</h3>\n"
                    "  <p class=\"booking-sub\">" + escapeHtml(carText) + " &middot; Recorded at " +
                    formatNumber(b.mileageKm) + " km</p>\n" +
                    statusStepper(b.status);
            if (isValidTransition(b.status, BookingStatus::CANCELLED)) {
                body += "<div class=\"booking-actions\">" +
                        postForm(context, "/bookings/cancel", "inline-form") +
                        hidden("booking_id", std::to_string(b.id)) + "\n" +
                        button("Cancel booking", "btn-danger-soft") + "</form></div>\n";
            }
            body += "</article>\n";
        }
        body += "</div>\n";
    }
    return page(context, "My Bookings", body, "", true);
}

std::string renderNotificationsPage(const PageContext& context,
                                    const std::vector<Notification>& notifications) {
    int unread = 0;
    for (const Notification& n : notifications) {
        if (!n.read) ++unread;
    }

    std::string body =
        "<section class=\"hero-banner hero-rose\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconBell(14) + " Real-Time Updates &amp; Reminders</span>\n"
        "    <h1>Notifications Center</h1>\n"
        "    <p>Live service status transitions and automated reminders dispatched 24 hours ahead.</p>\n"
        "  </div>\n"
        "  <div class=\"live-pill\" id=\"live-feed-pill\"><span class=\"live-dot\"></span> Live Polling (15s)</div>\n"
        "</section>\n"
        "<div class=\"notif-toolbar\">\n"
        "  <div class=\"filter-pills\">\n"
        "    <button type=\"button\" class=\"filter-pill active\" data-notif-filter=\"all\">All (" +
        std::to_string(notifications.size()) + ")</button>\n"
        "    <button type=\"button\" class=\"filter-pill\" data-notif-filter=\"unread\">Unread (" +
        std::to_string(unread) + ")</button>\n"
        "  </div>\n"
        "</div>\n"
        "<div class=\"notif-list\" id=\"notifications-feed\" data-csrf=\"" +
        escapeHtml(context.csrfToken) + "\">\n";

    if (notifications.empty()) {
        body += "<div class=\"empty-state glass-card\">" + iconBell(42) +
                "<h3>All caught up!</h3>"
                "<p>Reminders and real-time booking updates will appear here automatically.</p></div>\n";
    }
    for (auto it = notifications.rbegin(); it != notifications.rend(); ++it) {
        const std::string& msg = it->message;
        std::string kind = "info";
        std::string icon = iconBell(18);
        if (msg.find("Reminder:") != std::string::npos) {
            kind = "reminder";
            icon = iconClock(18);
        } else if (msg.find("COMPLETED") != std::string::npos) {
            kind = "completed";
            icon = iconCheck(18);
        } else if (msg.find("IN_SERVICE") != std::string::npos) {
            kind = "service";
            icon = iconWrench(18);
        } else if (msg.find("CANCELLED") != std::string::npos) {
            kind = "cancelled";
            icon = iconBell(18);
        }

        body += "<article class=\"notif-card glass-card kind-" + kind +
                (it->read ? " is-read" : " is-unread") + "\" data-read=\"" +
                (it->read ? "1" : "0") + "\" data-notif-id=\"" + std::to_string(it->id) + "\">\n"
                "  <div class=\"notif-icon\">" + icon + "</div>\n"
                "  <div class=\"notif-content\">\n"
                "    <p class=\"" + (it->read ? "" : "unread") + "\">" + escapeHtml(msg) + "</p>\n"
                "    <span class=\"notif-meta\">Event #" + std::to_string(it->id) +
                (it->read ? " &middot; Read" : " &middot; Unread") + "</span>\n"
                "  </div>\n";
        if (!it->read) {
            body += postForm(context, "/notifications/read", "inline-form") +
                    hidden("id", std::to_string(it->id)) + "\n" +
                    button("Mark as read", "btn-soft-sm") + "</form>\n";
        }
        body += "</article>\n";
    }
    body += "</div>\n";

    // Fallback refresh only if JavaScript is disabled; app.js polls /api/notifications smoothly.
    const std::string head =
        "  <noscript><meta http-equiv=\"refresh\" content=\"15\"></noscript>\n";
    return page(context, "Notifications", body, head, true);
}

std::string renderAdminDashboard(const PageContext& context,
                                 const std::vector<Appointment>& appointments,
                                 std::optional<BookingStatus> filter,
                                 const std::vector<Appointment>& allAppointments) {
    const auto& source = allAppointments.empty() ? appointments : allAppointments;
    std::map<BookingStatus, int> counts;
    for (BookingStatus s : kStatuses) counts[s] = 0;
    for (const Appointment& a : source) ++counts[a.booking.status];
    const int total = static_cast<int>(source.size());

    std::string body =
        "<section class=\"hero-banner hero-violet\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconShield(14) + " Operations Command Center</span>\n"
        "    <h1>Admin Dashboard</h1>\n"
        "    <p>Monitor workshop bay load, filter appointments, and advance service statuses in real time.</p>\n"
        "  </div>\n"
        "  <div class=\"search-box\">" + iconSearch(16) +
        "<input type=\"search\" id=\"admin-search\" placeholder=\"Search plate, customer, package...\"></div>\n"
        "</section>\n"
        "<section class=\"stats-grid stats-5\">\n" +
        statTile("tone-indigo", iconCalendar(20), std::to_string(total), "Total Bookings") +
        statTile("tone-amber", iconClock(20), std::to_string(counts[BookingStatus::PENDING]), "Pending") +
        statTile("tone-cyan", iconCheck(20), std::to_string(counts[BookingStatus::CONFIRMED]), "Confirmed") +
        statTile("tone-violet", iconWrench(20), std::to_string(counts[BookingStatus::IN_SERVICE]), "In Service") +
        statTile("tone-emerald", iconSpark(20), std::to_string(counts[BookingStatus::COMPLETED]), "Completed") +
        "</section>\n"
        "<section class=\"glass-card chart-panel\">\n"
        "  <div class=\"card-title-row\"><span class=\"title-icon tone-violet\">" +
        iconGauge(18) +
        "</span><div><h2>Appointment Pipeline Analytics</h2>"
        "<p class=\"sub\">Live distribution across workflow states (rendered as pure SVG).</p></div></div>\n" +
        adminDonutChart(counts, total) +
        "</section>\n"
        "<div class=\"admin-toolbar\">\n"
        "  <div class=\"filters\">\n"
        "    <a href=\"/admin\" class=\"filter-pill" + std::string(!filter ? " active" : "") +
        "\">ALL (" + std::to_string(total) + ")</a>\n";
    for (BookingStatus status : kStatuses) {
        const bool isActive = filter && *filter == status;
        body += "    <a href=\"/admin?status=" + toString(status) + "\" class=\"filter-pill" +
                (isActive ? " active" : "") + "\">" + toString(status) + " (" +
                std::to_string(counts[status]) + ")</a>\n";
    }
    body += "  </div>\n"
            "  <span class=\"pill-muted\">Showing " + std::to_string(appointments.size()) + " " +
            (filter ? toString(*filter) + " " : "") + "appointment(s)</span>\n"
            "</div>\n";

    if (appointments.empty()) {
        body += "<div class=\"empty-state glass-card\">" + iconShield(42) +
                "<h3>No matching appointments</h3>"
                "<p>Try switching status filters or wait for new customer bookings to arrive.</p></div>\n";
    } else {
        body += "<div class=\"admin-grid\" id=\"admin-list\">\n";
        for (const Appointment& a : appointments) {
            const Booking& b = a.booking;
            const std::string searchText =
                a.customerName + " " + a.plateNumber + " " + b.servicePackage + " " + b.date;
            body += "<article class=\"admin-card glass-card status-edge-" + toString(b.status) +
                    "\" data-search=\"" + escapeHtml(searchText) + "\">\n"
                    "  <div class=\"booking-top\">\n"
                    "    <div class=\"booking-id-block\"><span class=\"bk-num\">#" +
                    std::to_string(b.id) + "</span>" + badge(b.status) + "</div>\n"
                    "    <div class=\"booking-when\">" + iconCalendar(14) + "<strong>" +
                    escapeHtml(b.date) + "</strong><span>" + escapeHtml(b.slot) + "</span></div>\n"
                    "  </div>\n"
                    "  <div class=\"admin-customer\">\n"
                    "    <span class=\"plate-badge sm\">" + escapeHtml(a.plateNumber) + "</span>\n"
                    "    <strong>" + escapeHtml(a.customerName) + "</strong>\n"
                    "  </div>\n"
                    "  <p class=\"admin-pkg\">" + escapeHtml(b.servicePackage) + "</p>\n"
                    "  <div class=\"admin-actions\">\n";
            for (BookingStatus next : kStatuses) {
                if (!isValidTransition(b.status, next)) continue;
                const std::string btnCls = next == BookingStatus::CANCELLED ? "btn-danger-soft"
                                         : next == BookingStatus::COMPLETED ? "btn-emerald"
                                         : next == BookingStatus::IN_SERVICE ? "btn-violet"
                                                                             : "btn-primary";
                body += postForm(context, "/admin/status", "inline-form") +
                        hidden("booking_id", std::to_string(b.id)) +
                        hidden("status", toString(next)) + "\n" +
                        button("Mark " + toString(next), btnCls) + "</form>\n";
            }
            body += "  </div>\n</article>\n";
        }
        body += "</div>\n";
    }
    return page(context, "Admin Dashboard", body, "", true);
}

std::string renderServiceCentersPage(const PageContext& context,
                                     const std::vector<ServiceCenter>& centers) {
    const bool hasKey = !context.googleMapsApiKey.empty();
    int totalBays = 0;
    for (const auto& c : centers) totalBays += c.expressBays;

    const double defLat = centers.empty() ? 6.9271 : centers[0].lat;
    const double defLon = centers.empty() ? 79.8612 : centers[0].lon;

    std::string body =
        "<section class=\"hero-banner hero-emerald\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconPin(14) + " Google Maps Platform Integration</span>\n"
        "    <h1>Service Centers Map</h1>\n"
        "    <p>Locate certified AutoPulse workshops, check distance from your GPS position, "
        "search nearby repair shops, and launch turn-by-turn Google Maps directions.</p>\n"
        "  </div>\n"
        "  <div class=\"hero-map-btns\">\n"
        "    <button type=\"button\" class=\"btn btn-glass\" id=\"locate-gps-btn\">" +
        iconPin(16) + "<span>Use My GPS</span></button>\n" +
        (hasKey ? "<button type=\"button\" class=\"btn btn-glass\" id=\"places-search-btn\">" +
                      iconSearch(15) + "<span>Find Nearby Workshops</span></button>\n"
                : "") +
        "  </div>\n"
        "</section>\n"
        "<section class=\"stats-grid\">\n" +
        statTile("tone-emerald", iconPin(22), std::to_string(centers.size()), "Certified Centers") +
        statTile("tone-cyan", iconWrench(22), std::to_string(totalBays), "Express Service Bays") +
        statTile("tone-indigo", iconSpark(22), "4.8 / 5", "Customer Rating") +
        statTile("tone-amber", iconClock(22), hasKey ? "JS SDK Live" : "Embed Mode", "Google Maps Mode") +
        "</section>\n";

    if (!hasKey) {
        body += "<div class=\"notice notice-info maps-key-banner\">" + iconPin(18) +
                "<div><strong>Interactive Embedded Google Maps is active.</strong> "
                "To unlock custom colourful pins, live route directions, and Google Places search, set "
                "<code>$env:GOOGLE_MAPS_API_KEY=&quot;YOUR_KEY&quot;</code> before starting the server.</div></div>\n";
    }

    body += "<div class=\"maps-layout\">\n"
            "  <section class=\"glass-card map-card-main\">\n"
            "    <div class=\"map-toolbar\">\n"
            "      <div class=\"map-status-wrap\"><span class=\"live-dot\"></span>"
            "<span id=\"map-status-text\">" +
            std::string(hasKey ? "Google Maps JavaScript API ready"
                               : "Showing Google Maps interactive embed") +
            "</span></div>\n"
            "      <a id=\"open-gmaps-directions\" class=\"btn btn-soft-sm\" target=\"_blank\" rel=\"noopener noreferrer\" "
            "href=\"https://www.google.com/maps/dir/?api=1&amp;destination=" +
            std::to_string(defLat) + "," + std::to_string(defLon) +
            "\">Open Directions &rarr;</a>\n"
            "    </div>\n"
            "    <div class=\"map-shell map-large\" id=\"autopulse-map\" data-mode=\"" +
            std::string(hasKey ? "sdk" : "embed") + "\" data-default-lat=\"" +
            std::to_string(defLat) + "\" data-default-lon=\"" + std::to_string(defLon) + "\">\n" +
            (hasKey ? ""
                    : "      <iframe id=\"google-maps-iframe\" title=\"Google Maps Service Centers\" "
                      "loading=\"lazy\" referrerpolicy=\"no-referrer-when-downgrade\" "
                      "src=\"https://www.google.com/maps?q=" +
                      std::to_string(defLat) + "," + std::to_string(defLon) +
                      "&amp;z=13&amp;output=embed\"></iframe>\n") +
            "    </div>\n"
            "    <div id=\"directions-summary\" class=\"directions-summary hidden\"></div>\n"
            "  </section>\n"
            "  <aside class=\"centers-sidebar\">\n"
            "    <div class=\"section-head\"><h2>Certified Centers</h2>"
            "<span class=\"pill-muted\">Click to focus</span></div>\n"
            "    <div class=\"centers-list centers-detailed\" id=\"gps-centers-list\">\n";

    for (std::size_t i = 0; i < centers.size(); ++i) {
        const auto& c = centers[i];
        body += "      <article class=\"center-card glass-card center-item" +
                std::string(i == 0 ? " is-selected" : "") +
                "\" role=\"button\" tabindex=\"0\" data-id=\"" + std::to_string(c.id) +
                "\" data-name=\"" + escapeHtml(c.name) +
                "\" data-address=\"" + escapeHtml(c.address) +
                "\" data-specialty=\"" + escapeHtml(c.specialty) +
                "\" data-phone=\"" + escapeHtml(c.phone) +
                "\" data-hours=\"" + escapeHtml(c.hours) +
                "\" data-bays=\"" + std::to_string(c.expressBays) +
                "\" data-rating=\"" + formatRating(c.rating) +
                "\" data-lat=\"" + std::to_string(c.lat) +
                "\" data-lon=\"" + std::to_string(c.lon) + "\">\n"
                "        <div class=\"center-card-head\"><strong>" + escapeHtml(c.name) +
                "</strong><span class=\"dist-pill\">" + formatRating(c.rating) +
                " &#9733;</span></div>\n"
                "        <p class=\"center-addr\">" + escapeHtml(c.address) + "</p>\n"
                "        <div class=\"center-tags\">"
                "<span class=\"habit-chip\">" + escapeHtml(c.specialty) + "</span>"
                "<span class=\"pill-muted\">" + std::to_string(c.expressBays) + " bays</span></div>\n"
                "        <div class=\"center-meta-row\"><span>" + escapeHtml(c.hours) +
                "</span><span>" + escapeHtml(c.phone) + "</span></div>\n"
                "        <div class=\"center-card-actions\">\n"
                "          <a class=\"btn btn-soft-sm\" target=\"_blank\" rel=\"noopener noreferrer\" "
                "href=\"https://www.google.com/maps/dir/?api=1&amp;destination=" +
                std::to_string(c.lat) + "," + std::to_string(c.lon) + "\">Directions</a>\n" +
                (context.signedIn ? "          <a class=\"btn btn-soft-sm\" href=\"/cars\">Book Service</a>\n"
                                  : "          <a class=\"btn btn-soft-sm\" href=\"/\">Sign in to Book</a>\n") +
                "        </div>\n"
                "      </article>\n";
    }
    body += "    </div>\n"
            "  </aside>\n"
            "</div>\n";

    return page(context, "Service Centers Map", body, googleMapsHead(context), true);
}

std::string renderArchitecturePage(const PageContext& context, int carCount, int bookingCount,
                                   int unreadCount) {
    std::string body =
        "<section class=\"hero-banner hero-indigo\">\n"
        "  <div>\n"
        "    <span class=\"hero-kicker\">" + iconLayers(14) + " System Engineering Blueprint</span>\n"
        "    <h1>Modern Technology Architecture</h1>\n"
        "    <p>Clean layered C++17 architecture with zero external runtime bloat, cryptographic "
        "auth, predictive AI engine, REST JSON APIs, and progressive web UI.</p>\n"
        "  </div>\n"
        "  <a href=\"/api/health\" class=\"btn btn-glass\">Inspect Live /api/health</a>\n"
        "</section>\n"
        "<section class=\"stats-grid\">\n" +
        statTile("tone-cyan", iconLayers(22), "5 Layers", "Clean Architecture") +
        statTile("tone-violet", iconShield(22), "PBKDF2 + CSRF", "Security Middleware") +
        statTile("tone-emerald", iconSpark(22), "4 Signals", "Predictive AI Alerts") +
        statTile("tone-amber", iconCalendar(22), std::to_string(bookingCount), "Live Bookings Stored") +
        "</section>\n"
        "<section class=\"glass-card arch-diagram-card\">\n"
        "  <div class=\"card-title-row\"><span class=\"title-icon tone-indigo\">" +
        iconLayers(18) +
        "</span><div><h2>Interactive Layered Architecture Flow</h2>"
        "<p class=\"sub\">Every request traverses strict responsibility boundaries from UI to storage.</p></div></div>\n"
        "  <div class=\"arch-layers\">\n"
        "    <div class=\"arch-layer l-cyan\">\n"
        "      <div class=\"layer-num\">01</div>\n"
        "      <div class=\"layer-info\"><strong>Presentation Layer &middot; Modern Colourful Web UI</strong>"
        "<span>Responsive Glassmorphic HTML5/CSS3 &bull; Inline SVG Charts &amp; Gauges &bull; Dark/Light Mode &bull; Voice &amp; GPS Web APIs</span></div>\n"
        "      <div class=\"layer-tags\"><span>ui.cpp</span><span>style.css</span><span>app.js</span></div>\n"
        "    </div>\n"
        "    <div class=\"arch-arrow\">&darr; HTTP/1.1 &middot; SameSite Cookies &middot; JSON / SSR</div>\n"
        "    <div class=\"arch-layer l-indigo\">\n"
        "      <div class=\"layer-num\">02</div>\n"
        "      <div class=\"layer-info\"><strong>API Gateway &amp; Security Middleware</strong>"
        "<span>Host Guard &bull; Request Size &amp; Timeout Limits &bull; CSRF Token Validation &bull; RBAC Route Guards &bull; Structured JSON Errors</span></div>\n"
        "      <div class=\"layer-tags\"><span>server.cpp</span><span>app.cpp</span><span>error.h</span></div>\n"
        "    </div>\n"
        "    <div class=\"arch-arrow\">&darr; Typed Service Calls &middot; OpResult Contract</div>\n"
        "    <div class=\"arch-layer l-violet\">\n"
        "      <div class=\"layer-num\">03</div>\n"
        "      <div class=\"layer-info\"><strong>Domain Service Layer</strong>"
        "<span>AuthService (PBKDF2-SHA256) &bull; CarService &bull; BookingService (Bay Capacity &amp; FSM) &bull; AdminService &bull; NotificationService</span></div>\n"
        "      <div class=\"layer-tags\"><span>auth.cpp</span><span>car.cpp</span><span>booking.cpp</span><span>admin.cpp</span></div>\n"
        "    </div>\n"
        "    <div class=\"arch-arrow\">&darr; Plug-in Provider Interface &middot; Async Event Dispatch</div>\n"
        "    <div class=\"arch-layer l-emerald\">\n"
        "      <div class=\"layer-num\">04</div>\n"
        "      <div class=\"layer-info\"><strong>AI Recommendation &amp; Predictive Engine</strong>"
        "<span>Mileage + Driving Habit Analysis &bull; Component Wear Modeling &bull; LLM/ML Extension Interface (<code>RecommendationProvider</code>)</span></div>\n"
        "      <div class=\"layer-tags\"><span>ai.h</span><span>ai.cpp</span><span>rules.h</span></div>\n"
        "    </div>\n"
        "    <div class=\"arch-arrow\">&darr; Atomic-Style Persist &amp; Fan-Out Channels</div>\n"
        "    <div class=\"arch-layer l-amber\">\n"
        "      <div class=\"layer-num\">05</div>\n"
        "      <div class=\"layer-info\"><strong>Persistence &amp; Multi-Channel Event Bus</strong>"
        "<span>TSV Relational Tables (Users, Cars, Bookings, Notifications, Reminders) &bull; In-App Feed &bull; Console &amp; Webhook Channels</span></div>\n"
        "      <div class=\"layer-tags\"><span>db.cpp</span><span>notify.cpp</span><span>data/*.tsv</span></div>\n"
        "    </div>\n"
        "  </div>\n"
        "</section>\n"
        "<div class=\"two-col-wide\">\n"
        "  <section class=\"glass-card\">\n"
        "    <h2>REST &amp; JSON Endpoints</h2>\n"
        "    <div class=\"endpoint-list\">\n"
        "      <div><span class=\"http-get\">GET</span><code>/api/health</code><span>Architecture &amp; live status</span></div>\n"
        "      <div><span class=\"http-get\">GET</span><code>/api/centers</code><span>Certified centers JSON (Google Maps)</span></div>\n"
        "      <div><span class=\"http-get\">GET</span><code>/api/slots?date=YYYY-MM-DD</code><span>Real-time bay capacity</span></div>\n"
        "      <div><span class=\"http-get\">GET</span><code>/api/recommendation?car_id=N</code><span>AI wear &amp; alert JSON</span></div>\n"
        "      <div><span class=\"http-get\">GET</span><code>/api/notifications</code><span>Live alert polling feed</span></div>\n"
        "    </div>\n"
        "  </section>\n"
        "  <section class=\"glass-card\">\n"
        "    <h2>Agile Scrum Delivery Timeline</h2>\n"
        "    <div class=\"sprint-list\">\n"
        "      <div class=\"sprint-item s1\"><strong>Sprint 1 &middot; Foundation</strong><span>User auth, car profiles, rule-based AI engine, TSV persistence &amp; core booking.</span></div>\n"
        "      <div class=\"sprint-item s2\"><strong>Sprint 2 &middot; Production UI &amp; Ops</strong><span>Bay scheduling, reminders, webhook bus, admin dashboard, RBAC, predictive AI UI, GPS &amp; Voice bonus features.</span></div>\n"
        "    </div>\n"
        "    <p class=\"arch-session-stat\">Session snapshot: <strong>" +
        std::to_string(carCount) + "</strong> vehicle(s) &middot; <strong>" +
        std::to_string(unreadCount) + "</strong> unread alert(s).</p>\n"
        "  </section>\n"
        "</div>\n";
    return page(context, "Technology Architecture", body, "", true);
}

std::string renderErrorPage(const PageContext& context, const std::string& message) {
    std::string body =
        "<section class=\"empty-state glass-card error-card\">\n"
        "  <div class=\"error-badge\">!</div>\n"
        "  <h1>Something went wrong</h1>\n" +
        notice(message, "warn") +
        "  <div class=\"error-actions\">\n"
        "    <a href=\"" + std::string(context.signedIn ? "/cars" : "/") +
        "\" class=\"btn btn-gradient\">Return to Dashboard</a>\n"
        "    <a href=\"/architecture\" class=\"btn btn-soft\">View Architecture</a>\n"
        "  </div>\n"
        "</section>\n";
    return page(context, "Something went wrong", body);
}

}  // namespace smartcar::ui
