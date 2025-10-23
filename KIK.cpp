#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <cmath>
#include <iomanip>

// Tryby pracy programu
enum class Mode {
    NONE,
    ENCRYPT,
    DECRYPT,
    GENERATE_STATS,
    CALCULATE_CHI
};

// Struktura przechowująca konfigurację z linii poleceń
struct Config {
    Mode mode = Mode::NONE;
    std::string inputFile;
    std::string outputFile;
    std::string keyFile;
    std::string statsFile;
    std::string referenceFile;
    int ngram_size = 0;
};

// Funkcja pomocnicza do wczytywania zawartości pliku
bool read_file_content(const std::string& filename, std::string& content) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Blad: Nie mozna otworzyc pliku: " << filename << std::endl;
        return false;
    }
    content.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    return true;
}

// Funkcja pomocnicza do zapisywania danych do pliku
bool write_to_file(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Blad: Nie mozna otworzyc pliku do zapisu: " << filename << std::endl;
        return false;
    }
    file << content;
    file.close();
    return true;
}

// Przetwarzanie tekstu: wielkie litery, usuwanie znaków niebędących literami
std::string preprocess_text(const std::string& raw_text) {
    std::string processed_text;
    for (char c : raw_text) {
        if (std::isalpha(c)) {
            processed_text += std::toupper(c);
        }
    }
    return processed_text;
}

// --- ZADANIE 1: Szyfrowanie / Deszyfrowanie ---

bool load_key(const std::string& filename, std::map<char, char>& encrypt_map, std::map<char, char>& decrypt_map) {
    std::ifstream key_file(filename);
    if (!key_file.is_open()) {
        std::cerr << "Blad: Nie mozna otworzyc pliku z kluczem: " << filename << std::endl;
        return false;
    }
    char from, to;
    while (key_file >> from >> to) {
        encrypt_map[std::toupper(from)] = std::toupper(to);
        decrypt_map[std::toupper(to)] = std::toupper(from);
    }
    key_file.close();
    return true;
}

std::string apply_cipher(const std::string& text, const std::map<char, char>& key_map) {
    std::string result;
    for (char c : text) {
        if (key_map.count(c)) {
            result += key_map.at(c);
        }
        else {
            // W razie gdyby znak nie był w kluczu (nie powinno się zdarzyć dla alfabetu)
            result += c;
        }
    }
    return result;
}

// --- ZADANIE 2: Statystyki n-gramów ---

std::map<std::string, int> calculate_ngrams(const std::string& text, int n) {
    std::map<std::string, int> counts;
    if (n <= 0 || text.length() < n) {
        return counts;
    }
    for (size_t i = 0; i <= text.length() - n; ++i) {
        counts[text.substr(i, n)]++;
    }
    return counts;
}

// --- ZADANIE 3: Test Chi-kwadrat ---

std::map<std::string, double> load_reference_data(const std::string& filename) {
    std::map<std::string, double> ref_data;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Blad: Nie mozna otworzyc pliku z danymi referencyjnymi: " << filename << std::endl;
        return ref_data;
    }
    std::string ngram;
    double probability;
    while (file >> ngram >> probability) {
        ref_data[ngram] = probability;
    }
    file.close();
    return ref_data;
}

double calculate_chi_squared(const std::map<std::string, int>& observed_counts, const std::map<std::string, double>& reference_probs) {
    long long total_ngrams = 0;
    for (const auto& pair : observed_counts) {
        total_ngrams += pair.second;
    }

    if (total_ngrams == 0) return 0.0;

    double chi_squared_value = 0.0;

    for (const auto& ref_pair : reference_probs) {
        const std::string& ngram = ref_pair.first;
        double probability = ref_pair.second;

        double expected_count = total_ngrams * probability;

        double observed_count = 0;
        if (observed_counts.count(ngram)) {
            observed_count = observed_counts.at(ngram);
        }

        if (expected_count > 0) {
            double difference = observed_count - expected_count;
            chi_squared_value += (difference * difference) / expected_count;
        }
    }

    return chi_squared_value;
}


// Funkcja do parsowania argumentów
bool parse_arguments(int argc, char* argv[], Config& config) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-e") {
            config.mode = Mode::ENCRYPT;
        }
        else if (arg == "-d") {
            config.mode = Mode::DECRYPT;
        }
        else if (arg == "-i" && i + 1 < argc) {
            config.inputFile = argv[++i];
        }
        else if (arg == "-o" && i + 1 < argc) {
            config.outputFile = argv[++i];
        }
        else if (arg == "-k" && i + 1 < argc) {
            config.keyFile = argv[++i];
        }
        else if ((arg == "-g1" || arg == "-g2" || arg == "-g3" || arg == "-g4") && i + 1 < argc) {
            config.mode = Mode::GENERATE_STATS;
            config.ngram_size = arg[2] - '0';
            config.statsFile = argv[++i];
        }
        else if ((arg == "-r1" || arg == "-r2" || arg == "-r3" || arg == "-r4") && i + 1 < argc) {
            config.ngram_size = arg[2] - '0';
            config.referenceFile = argv[++i];
        }
        else if (arg == "-s") {
            config.mode = Mode::CALCULATE_CHI;
        }
        else {
            std::cerr << "Blad: Nieznany lub niekompletny argument: " << arg << std::endl;
            return false;
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    Config config;
    if (!parse_arguments(argc, argv, config)) {
        return 1;
    }

    if (config.inputFile.empty()) {
        std::cerr << "Blad: Nie podano pliku wejsciowego (-i)." << std::endl;
        return 1;
    }

    std::string raw_text;
    if (!read_file_content(config.inputFile, raw_text)) {
        return 1;
    }

    std::string text = preprocess_text(raw_text);


    switch (config.mode) {
    case Mode::ENCRYPT:
    case Mode::DECRYPT: {
        if (config.outputFile.empty() || config.keyFile.empty()) {
            std::cerr << "Blad: Do szyfrowania/deszyfrowania wymagane sa flagi -o i -k." << std::endl;
            return 1;
        }
        std::map<char, char> encrypt_map, decrypt_map;
        if (!load_key(config.keyFile, encrypt_map, decrypt_map)) {
            return 1;
        }
        const auto& key_map = (config.mode == Mode::ENCRYPT) ? encrypt_map : decrypt_map;
        std::string result_text = apply_cipher(text, key_map);
        if (!write_to_file(config.outputFile, result_text)) {
            return 1;
        }
        std::cout << "Operacja zakonczona pomyslnie. Wynik zapisano do: " << config.outputFile << std::endl;
        break;
    }
    case Mode::GENERATE_STATS: {
        if (config.statsFile.empty()) {
            std::cerr << "Blad: Nie podano pliku wyjsciowego dla statystyk (-gX)." << std::endl;
            return 1;
        }
        auto ngram_counts = calculate_ngrams(text, config.ngram_size);
        std::stringstream ss;
        ss << "n-gram" << " " << "licznosc" << std::endl;
        for (const auto& pair : ngram_counts) {
            ss << pair.first << " " << pair.second << std::endl;
        }
        if (!write_to_file(config.statsFile, ss.str())) {
            return 1;
        }
        std::cout << "Statystyki wygenerowane pomyslnie. Wynik zapisano do: " << config.statsFile << std::endl;
        break;
    }
    case Mode::CALCULATE_CHI: {
        if (config.referenceFile.empty() || config.ngram_size == 0) {
            std::cerr << "Blad: Do obliczenia testu chi-kwadrat wymagane sa flagi -s oraz -rX." << std::endl;
            return 1;
        }
        auto ref_data = load_reference_data(config.referenceFile);
        if (ref_data.empty()) return 1;

        auto observed_counts = calculate_ngrams(text, config.ngram_size);
        double chi_value = calculate_chi_squared(observed_counts, ref_data);

        std::cout << "Obliczona wartosc testu chi-kwadrat: " << std::fixed << std::setprecision(4) << chi_value << std::endl;
        break;
    }
    case Mode::NONE:
        std::cerr << "Blad: Nie okreslono trybu pracy programu (np. -e, -d, -g1, -s)." << std::endl;
        return 1;
    }

    return 0;
}