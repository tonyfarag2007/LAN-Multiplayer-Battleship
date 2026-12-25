#include <SFML/Network.hpp>
#include <iostream>

void startHosting(sf::TcpListener& listener) {
    listener.listen(53000);
    listener.setBlocking(false);

    if (const std::optional<sf::IpAddress> myIp = sf::IpAddress::getLocalAddress(); myIp.has_value()) {
        std::cout << "Hosting on: " << myIp->toString() << std::endl;
    }
}

sf::Socket::Status tryAccept(sf::TcpListener& listener, sf::TcpSocket& socket) {
    sf::Socket::Status status = listener.accept(socket); // returns immediately now
    if (status == sf::Socket::Status::Done) {
        socket.setBlocking(false); // switch the game socket to non-blocking once connected
        std::cout << "Client connected!" << std::endl;
    }
    return status; // Done, NotReady, or Error, caller decides what to do
}

sf::Socket::Status connectToHost(sf::TcpSocket& socket, const sf::IpAddress& ip) {
    socket.setBlocking(true);
    sf::Socket::Status s = socket.connect(ip, 53000, sf::seconds(5));
    std::cout << "connect() returned " << static_cast<int>(s) << std::endl;
    if (s == sf::Socket::Status::Done) socket.setBlocking(false);
    else socket.disconnect();
    return s;
}