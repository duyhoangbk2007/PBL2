#ifndef PBL2_CORE_MODELS_ROOM_H
#define PBL2_CORE_MODELS_ROOM_H

#include <string>
#include "../data_structures/DoublyLinkedList.h"
class Showtime;
class Seat;
class Room {
private:
    std::string roomId;
    std::string name;
    int rowCount;
    int columnCount;
    bool active;

    DoublyLinkedList<Seat*> seats;  
    DoublyLinkedList<Showtime*> showtimes;
public:

    Room(const std::string& roomId, const std::string& name, int rowCount, int columnCount, bool active);
    
    const std::string& getRoomId() const;
    const std::string& getName() const;
    int getRowCount() const;
    int getColumnCount() const;
    bool isActive() const;

    void setName(const std::string& name);
    void setRowCount(int rowCount);
    void setColumnCount(int columnCount);
    void setActive(bool active);

    bool linkSeat(Seat* seat);
    bool unlinkSeat(Seat* seat);
    bool linkShowtime(Showtime* showtime);
    bool unlinkShowtime(Showtime* showtime);
    
    int getSeatCount() const;
    Seat* getSeatAt(int index);
    int getShowtimeCount() const;
    const Showtime* getShowtimeAt(int index);
    
    Seat* findSeat(const std::string& seatId);
    Showtime* findShowtime(const std::string& showtimeId);
};

#endif
