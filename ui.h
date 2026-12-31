#pragma once

#include <optional>
#include <string>
#include <vector>

#include "admin.h"
#include "ai.h"
#include "booking.h"
#include "db.h"

namespace smartcar::ui {

struct ServiceCenter {
    int id = 0;
    std::string name;
    std::string address;
    std::string specialty;
    std::string phone;
    std::string hours;
    double lat = 0.0;
    double lon = 0.0;
    double rating = 4.8;
    int expressBays = 2;
};

// Who is looking at the page. Default means signed out.
struct PageContext {
    std::string csrfToken;
    bool signedIn = false;
    bool admin = false;
    std::string activePath;
    std::string userName;
    int unreadCount = 0;
    std::string googleMapsApiKey;
};

std::string escapeHtml(const std::string& text);

// An empty message shows no notice. Pages link to "/style.css" and "/app.js".
std::string renderAuthPage(const std::string& message = "");
std::string renderCarProfilePage(const PageContext& context, const std::vector<CarProfile>& cars,
                                 const std::string& message = "",
                                 const std::vector<ServiceInsight>& insights = {});
std::string renderRecommendationPage(const PageContext& context, const CarProfile& car,
                                     const Recommendation& recommendation,
                                     const std::string& today,
                                     const std::optional<ServiceInsight>& insight = std::nullopt);
std::string renderSlotPage(const PageContext& context, const CarProfile& car,
                           const Recommendation& recommendation, const std::string& date,
                           const std::vector<SlotAvailability>& slots,
                           const std::string& minDate = "");
std::string renderBookingsPage(const PageContext& context, const std::vector<Booking>& bookings,
                               const std::vector<CarProfile>& cars = {});
std::string renderNotificationsPage(const PageContext& context,
                                    const std::vector<Notification>& notifications);
std::string renderAdminDashboard(const PageContext& context,
                                 const std::vector<Appointment>& appointments,
                                 std::optional<BookingStatus> filter,
                                 const std::vector<Appointment>& allAppointments = {});
std::string renderServiceCentersPage(const PageContext& context,
                                     const std::vector<ServiceCenter>& centers);
std::string renderArchitecturePage(const PageContext& context, int carCount = 0,
                                   int bookingCount = 0, int unreadCount = 0);
std::string renderErrorPage(const PageContext& context, const std::string& message);

}  // namespace smartcar::ui
