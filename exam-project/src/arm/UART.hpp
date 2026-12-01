#ifndef ERTS_EXAM_UART_HPP
#define ERTS_EXAM_UART_HPP

#include <stdexcept>
#include <string>

class UART {
public:
    static UART& instance()
    {
        static UART uart;
        return uart;
    }

    UART(const UART&) = delete;
    UART& operator=(const UART&) = delete;

    void receive()
    {
        throw std::logic_error("UART::receive is not implemented");
    }

    void send(const std::string&)
    {
        throw std::logic_error("UART::send is not implemented");
    }

private:
    UART() = default;
};

#endif
