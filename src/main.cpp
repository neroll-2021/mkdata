#include <iostream>

#include <mkdata/mkdata.hpp>

int main() {
    mkdata::channel ch(std::cout);
    ch << "hello world!\n";
}
