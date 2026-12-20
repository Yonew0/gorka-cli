#include <chrono>
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <unistd.h>
#endif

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

int terminal_width() {
#if defined(__unix__) || defined(__APPLE__)
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0)
        return size.ws_col;
#endif
    return 80;
}

int terminal_height() {
#if defined(__unix__) || defined(__APPLE__)
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_row > 0)
        return size.ws_row;
#endif
    return 24;
}

int utf8_character_count(const std::string& text) {
    int count = 0;
    for (unsigned char byte : text)
        if ((byte & 0xC0) != 0x80) ++count;
    return count;
}

int main() {
    const std::vector<std::string> titles = {
        "Пунктир", "Ржавчина", "Размазня", "Говно напрямую",
        "Бабушкина Дрисня", "Пицца Бокс", "Безымянный", "Манговый Псыжик",
        "Шоколадный Фонтан", "Операция ИКС", "Сычуаньский соус",
        "Небесный разлом (Улыбка)", "Улыбка 2 (Небесный разлом 2)",
        "Спортмастер (Безымянный 2)", "Клякса", "Канистра (Цистерна)",
        "Желе (Паста)"
    };

    std::mt19937 rng(std::random_device{}());
    const int width = terminal_width();
    const int height = terminal_height();
    const int cell_width = 32;
    const int cell_height = 2;
    const int columns = std::max(1, width / cell_width);
    const int rows = std::max(1, height / cell_height);
    std::vector<std::pair<int, int>> positions;
    positions.reserve(static_cast<std::size_t>(columns * rows));

    // Shuffle all screen cells so each new title claims a fresh spot.
    std::vector<int> cells(static_cast<std::size_t>(columns * rows));
    for (int i = 0; i < columns * rows; ++i) cells[i] = i;
    std::shuffle(cells.begin(), cells.end(), rng);

    std::cout << "\033[?25l" << std::flush;
    for (std::size_t shown = 0; shown < cells.size(); ++shown) {
        const int cell = cells[shown];
        const int row = cell / columns;
        const int col = cell % columns;
        const std::string& title = titles[shown % titles.size()];
        const int max_x = std::max(0, width - utf8_character_count(title) - 1);
        const int x = std::min(col * cell_width, max_x);
        const int y = std::min(row * cell_height, std::max(0, height - 1));
        positions.emplace_back(x, y);
        std::cout << "\033[H\033[2J";
        for (std::size_t i = 0; i < shown; ++i) {
            std::cout << "\033[" << (positions[i].second + 1) << ';'
                      << (positions[i].first + 1) << 'H';
            print_rainbow(titles[i % titles.size()]);
        }
        std::cout << "\033[" << (y + 1) << ';' << (x + 1) << 'H';
        print_rainbow(title);
        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(350));
    }
    std::cout << "\033[?25h\033[0m\n";
}
