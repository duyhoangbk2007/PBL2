#pragma once

#include "../models/Seat.h"
#include <QColor>
#include <QString>

namespace SeatPalette {
inline constexpr const char* Standard = "#DBEAFE";
inline constexpr const char* Vip = "#FEF3C7";
inline constexpr const char* Couple = "#F3E8FF";
inline constexpr const char* Selected = "#16A34A";
inline constexpr const char* Sold = "#EF4444";
inline constexpr const char* Empty = "#F1F5F9";
inline constexpr const char* Text = "#25344E";
inline constexpr int CellWidth = 88;
inline constexpr int CellHeight = 62;
inline constexpr int RegularInset = 7;
inline constexpr int CoupleInset = 2;
inline constexpr int VerticalInset = 5;
inline constexpr int Radius = 9;

inline QColor color(SeatType type)
{
    switch (type) {
        case SeatType::STANDARD: return QColor(Standard);
        case SeatType::VIP: return QColor(Vip);
        case SeatType::COUPLE: return QColor(Couple);
    }
    return QColor(Empty);
}

inline QString name(SeatType type)
{
    switch (type) {
        case SeatType::STANDARD: return QString::fromUtf8("Ghế thường");
        case SeatType::VIP: return QString::fromUtf8("Ghế VIP");
        case SeatType::COUPLE: return QString::fromUtf8("Ghế đôi");
    }
    return {};
}

inline QString rowName(int row)
{
    QString name;
    while (row > 0) {
        --row;
        name.prepend(QChar('A' + row % 26));
        row /= 26;
    }
    return name;
}

inline QString legendStyle(const char* background, bool lightText = false)
{
    return QString("background:%1;color:%2;").arg(background, lightText ? "white" : Text);
}
}
