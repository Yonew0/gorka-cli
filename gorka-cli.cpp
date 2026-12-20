#include <chrono>
#include <algorithm>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <unistd.h>
#endif

int terminal_width() {
#if defined(__unix__) || defined(__APPLE__)
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0)
        return size.ws_col;
#endif
    return 80;
}

int utf8_character_count(const std::string& text) {
    int count = 0;
    for (unsigned char byte : text)
        if ((byte & 0xC0) != 0x80) ++count;
    return count;
}

void print_rainbow(const std::string& text) {
    constexpr int colors[] = {196, 208, 226, 46, 51, 21, 129};
    std::size_t color = 0;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        std::size_t length = lead < 0x80 ? 1 : (lead < 0xE0 ? 2 : (lead < 0xF0 ? 3 : 4));
        if (i + length > text.size()) length = 1;
        std::cout << "\033[38;5;" << colors[color % 7] << 'm'
                  << text.substr(i, length);
        i += length;
        ++color;
    }
    std::cout << "\033[0m";
}

int main() {
    // UTF-8 titles from the document, shown as a rolling end-credit list.
    const std::vector<std::string> titles = {
        "Пунктир",
        "Ржавчина",
        "Размазня",
        "Говно напрямую",
        "Бабушкина Дрисня",
        "Пицца Бокс",
        "Безымянный",
        "Манговый Псыжик",
        "Шоколадный Фонтан",
        "Операция ИКС",
        "Сычуаньский соус",
        "Небесный разлом (Улыбка)",
        "Улыбка 2 (Небесный разлом 2)",
        "Спортмастер (Безымянный 2)",
        "Клякса",
        "Канистра (Цистерна)",
        "Желе (Паста)"
    };

    constexpr int screen_height = 24;
    const int width = terminal_width();
    // Hide cursor; restore it on normal completion.
    std::cout << "\033[?25l" << std::flush;
    const int total = static_cast<int>(titles.size());
    for (int step = 0; step < total + screen_height; ++step) {
        std::cout << "\033[H\033[2J";
        const std::string heading = "ЛЕТОПИСЬ ГОРКИ";
        const int heading_padding = std::max(
            0, (width - utf8_character_count(heading)) / 2);
        std::cout << std::string(static_cast<std::size_t>(heading_padding), ' ')
                  << "\033[97m" << heading << "\033[0m\n\n";
        for (int row = 0; row < screen_height - 2; ++row) {
            const int title_index = step - (screen_height - 3 - row);
            if (title_index >= 0 && title_index < total) {
                const int padding = std::max(
                    0, (width - utf8_character_count(titles[title_index])) / 2);
                std::cout << std::string(static_cast<std::size_t>(padding), ' ');
                print_rainbow(titles[title_index]);
                std::cout << '\n';
            } else {
                std::cout << '\n';
            }
        }
        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(180));
    }
    std::cout << "\033[?25h\033[0m\n";
}
