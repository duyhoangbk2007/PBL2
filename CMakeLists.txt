
cmake_minimum_required(VERSION 3.21)
project(PBL2Cinema LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(pbl2_auth STATIC
    src/business/PricingService.cpp
    src/business/BookingService.cpp
    src/business/InvoiceService.cpp
    src/business/ReportService.cpp
    src/data_access/PricingRepository.cpp
    src/data_access/InvoiceRepository.cpp
    src/data_access/TicketRepository.cpp
    src/models/Pricing.cpp
    src/business/ShowtimeService.cpp
    src/business/MemberService.cpp
    src/business/StaffService.cpp
    src/data_access/MemberRepository.cpp
    src/business/MovieService.cpp
    src/business/RoomService.cpp
    src/business/SeatService.cpp
    src/data_access/MovieRepository.cpp
    src/data_access/RoomRepository.cpp
    src/data_access/SeatRepository.cpp
    src/data_access/ShowtimeRepository.cpp
    src/utils/DateTime.cpp
    src/utils/IdGenerator.cpp
    src/business/AuthService.cpp
    src/data_access/UserRepository.cpp
    src/data_access/RolePermissionRepository.cpp
    src/utils/FileIO.cpp
    src/utils/Validator.cpp
    src/models/User.cpp
    src/models/Invoice.cpp
    src/models/Member.cpp
    src/models/Movie.cpp
    src/models/Room.cpp
    src/models/Seat.cpp
    src/models/Showtime.cpp
    src/models/Ticket.cpp
)

set(gui_sources
    src/gui/HistoryWidgets.cpp
    src/gui/SalesHistoryAdapter.cpp
    src/gui/InvoiceHistoryView.cpp
    src/gui/TicketCancellationView.cpp
    src/gui/ReportView.cpp
    src/gui/PricingManagementView.cpp
    src/gui/BookingView.cpp
    src/gui/ShowtimeManagementView.cpp
    src/gui/MemberManagementView.cpp
    src/gui/StaffManagementView.cpp
    src/gui/CatalogView.cpp
    src/gui/MovieManagementView.cpp
    src/gui/RoomManagementView.cpp
    src/gui/SeatMapView.cpp
    src/gui/ApplicationContext.cpp
    src/gui/LoginView.cpp
    src/gui/LoginView.h
    src/gui/MainWindow.cpp
    src/gui/MainWindow.h
    src/gui/resources/gui.qrc
)

qt_add_executable(pbl2_gui WIN32 src/gui/main.cpp ${gui_sources})
target_link_libraries(pbl2_gui PRIVATE pbl2_auth Qt6::Widgets)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(test_booking_service tests/test_booking_service.cpp)
    target_link_libraries(test_booking_service PRIVATE pbl2_auth)
    add_test(NAME booking_service COMMAND test_booking_service)
    add_executable(test_application_context tests/GUI/test_application_context.cpp src/gui/ApplicationContext.cpp)
    target_link_libraries(test_application_context PRIVATE pbl2_auth Qt6::Core)
    add_test(NAME application_context COMMAND test_application_context)
    add_executable(test_login_view tests/GUI/test_login_view.cpp src/gui/LoginView.cpp src/gui/LoginView.h)
    target_link_libraries(test_login_view PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    add_test(NAME login_view COMMAND test_login_view -platform offscreen)
    add_executable(test_catalog_view tests/GUI/test_catalog_view.cpp src/gui/CatalogView.cpp src/gui/CatalogView.h src/gui/resources/gui.qrc)
    target_link_libraries(test_catalog_view PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME catalog_view COMMAND test_catalog_view -platform offscreen)
    add_executable(test_pricing_management_view tests/GUI/test_pricing_management_view.cpp src/gui/PricingManagementView.cpp src/gui/PricingManagementView.h src/gui/CatalogView.cpp src/gui/ApplicationContext.cpp)
    target_link_libraries(test_pricing_management_view PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    add_test(NAME pricing_management_view COMMAND test_pricing_management_view -platform offscreen)
    add_executable(test_invoice_history_view tests/GUI/test_invoice_history_view.cpp src/gui/InvoiceHistoryView.cpp src/gui/SalesHistoryAdapter.cpp src/gui/HistoryWidgets.cpp src/gui/PricingManagementView.cpp src/gui/CatalogView.cpp src/gui/ApplicationContext.cpp)
    target_include_directories(test_invoice_history_view PRIVATE src/gui)
    target_link_libraries(test_invoice_history_view PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    target_compile_definitions(test_invoice_history_view PRIVATE PBL2_GUI_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/GUI/data")
    add_test(NAME invoice_history_view COMMAND test_invoice_history_view -platform offscreen)
    add_executable(test_report_view tests/GUI/test_report_view.cpp src/gui/ReportView.cpp src/gui/SalesHistoryAdapter.cpp src/gui/HistoryWidgets.cpp src/gui/PricingManagementView.cpp src/gui/CatalogView.cpp src/gui/ApplicationContext.cpp)
    target_include_directories(test_report_view PRIVATE src/gui)
    target_link_libraries(test_report_view PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    target_compile_definitions(test_report_view PRIVATE PBL2_GUI_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/GUI/data")
    add_test(NAME report_view COMMAND test_report_view -platform offscreen)
    add_executable(test_booking_view tests/GUI/test_booking_view.cpp src/gui/BookingView.cpp src/gui/BookingView.h src/gui/CatalogView.cpp src/gui/PricingManagementView.cpp src/gui/ApplicationContext.cpp)
    target_include_directories(test_booking_view PRIVATE src/gui)
    target_link_libraries(test_booking_view PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    target_compile_definitions(test_booking_view PRIVATE PBL2_GUI_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/GUI/data")
    add_test(NAME booking_view COMMAND test_booking_view -platform offscreen)
    add_executable(test_ticket_cancellation_view tests/GUI/test_ticket_cancellation_view.cpp src/gui/TicketCancellationView.cpp src/gui/HistoryWidgets.cpp src/gui/SalesHistoryAdapter.cpp src/gui/PricingManagementView.cpp src/gui/CatalogView.cpp src/gui/ApplicationContext.cpp)
    target_include_directories(test_ticket_cancellation_view PRIVATE src/gui)
    target_link_libraries(test_ticket_cancellation_view PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    target_compile_definitions(test_ticket_cancellation_view PRIVATE PBL2_GUI_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/GUI/data")
    add_test(NAME ticket_cancellation_view COMMAND test_ticket_cancellation_view -platform offscreen)
    add_executable(test_gui_navigation tests/GUI/test_navigation.cpp tests/GUI/test_catalog.cpp tests/GUI/test_history.cpp ${gui_sources})
    target_include_directories(test_gui_navigation PRIVATE src/gui)
    target_link_libraries(test_gui_navigation PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    target_compile_definitions(test_gui_navigation PRIVATE PBL2_GUI_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/GUI/data")
    add_executable(test_gui_booking tests/GUI/test_booking.cpp ${gui_sources})
    target_include_directories(test_gui_booking PRIVATE src/gui)
    target_link_libraries(test_gui_booking PRIVATE pbl2_auth Qt6::Widgets Qt6::Test)
    target_compile_definitions(test_gui_booking PRIVATE PBL2_GUI_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/GUI/data")
    add_test(NAME gui_booking COMMAND test_gui_booking -platform offscreen)
    add_test(NAME gui_restart COMMAND test_gui_booking -platform offscreen --restart)
    add_test(NAME gui_navigation COMMAND test_gui_navigation -platform offscreen)
    add_test(NAME gui_history COMMAND test_gui_navigation -platform offscreen --history)
endif()
