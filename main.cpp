#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>   
#include <vector>
#include <chrono>    
#include <cstdlib>   
#include <locale>
#include <codecvt>  
#include <unordered_map>
#ifdef _WIN32
#endif
using namespace std;

using Text = u32string;
using Words = vector<Text>;
wstring_convert<codecvt_utf8<char32_t>, char32_t> converter;

ostream& operator<<(ostream& out, const Text& s) {
    return out << converter.to_bytes(s);
}

// ================= СЛУЖЕБНОЕ =================

bool isDigit(char32_t c) {
    return c >= '0' && c <= '9';
}

bool isSmall(char32_t c) {
    return (c >= 'a' && c <= 'z') || (c >= U'а' && c <= U'я') || c == U'ё';
}

char32_t lowerLetter(char32_t c) {
    if (c >= 'A' && c <= 'Z') return c - 'A' + 'a';
    if (c >= U'А' && c <= U'Я') return c - U'А' + U'а';
    if (c == U'Ё') return U'ё';
    return c;
}

char32_t upperLetter(char32_t c) {
    if (c >= 'a' && c <= 'z') return c - 'a' + 'A';
    if (c >= U'а' && c <= U'я') return c - U'а' + U'А';
    if (c == U'ё') return U'Ё';
    return c;
}

bool isLetter(char32_t c) {
    return isSmall(lowerLetter(c));
}

bool isSpace(char32_t c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0xA0;
}

bool isPunct(char32_t c) {
    static const Text signs = U".,;:!?-–—…";
    return signs.find(c) != Text::npos;
}

// копия слова из маленьких букв (нужна для сравнения)
Text toLow(Text s) {
    for (size_t i = 0; i < s.length(); i++) {
        s[i] = lowerLetter(s[i]);
    }
    return s;
}

// есть ли в слове цифра
bool hasDigit(Text w) {
    for (size_t i = 0; i < w.length(); i++) {
        if (isDigit(w[i])) return true;
    }
    return false;
}

// есть ли в слове буква
bool hasLetter(Text w) {
    for (size_t i = 0; i < w.length(); i++) {
        if (isLetter(w[i])) return true;
    }
    return false;
}

// есть ли в слове две одинаковые буквы
bool hasSameLetters(Text w) {
    w = toLow(w);
    for (size_t i = 0; i < w.length(); i++) {
        for (size_t j = i + 1; j < w.length(); j++) {
            if (isLetter(w[i]) && w[i] == w[j]) return true;
        }
    }
    return false;
}

// встречается ли первая буква слова ещё раз
bool firstRepeats(Text w) {
    w = toLow(w);
    if (w.empty() || !isLetter(w[0])) return false;      
    for (size_t i = 1; i < w.length(); i++) {
        if (w[i] == w[0]) return true;
    }
    return false;
}

// первая буква прописная
Text firstUp(Text w) {
    if (!w.empty()) w[0] = upperLetter(w[0]);
    return w;
}

// удалить из слова все символы, которые есть в строке del
Text removeChars(Text w, Text del) {
    del = toLow(del);
    Text res = U"";
    for (size_t i = 0; i < w.length(); i++) {
        char32_t c = lowerLetter(w[i]);
        if (del.find(c) == Text::npos) {   // символа нет в del - оставляем
            res += w[i];
        }
    }
    return res;
}

// цифры -> буквы 
Text digitsToLetters(Text w) {
    for (size_t i = 0; i < w.length(); i++) {
        if (w[i] >= '1' && w[i] <= '9') {
            w[i] = 'a' + (w[i] - '1');
        }
    }
    return w;
}

// все цифры в конец слова
Text digitsToEnd(Text w) {
    Text others = U"";
    Text digits = U"";
    for (size_t i = 0; i < w.length(); i++) {
        if (isDigit(w[i])) {
            digits += w[i];
        } else {
            others += w[i];
        }
    }
    return others + digits;
}

// ================= ВВОД И ПРАВКА =================

Text readText(istream& input) {
    string line;
    Text text;
    while (getline(input, line)) {
        Text part = converter.from_bytes(line);
        if (!part.empty() && part[0] == 0xFEFF) part.erase(0, 1);
        if (!text.empty()) text += ' ';
        text += part;
        // Одна точка в конце строки завершает ввод, многоточие оставляем
        size_t end = text.size();
        while (end > 0 && isSpace(text[end - 1])) end--;
        if (end > 0 && text[end - 1] == '.' && (end == 1 || text[end - 2] != '.')) break;
    }
    return text;
}

Text removeSpaces(const Text& text) {
    Text res;
    bool space = false;
    for (char32_t c : text) {
        if (isSpace(c)) {
            space = true;
        } else {
            if (space && !res.empty() && c != '.') res += ' ';
            res += c;
            space = false;
        }
    }
    return res;
}

Text removePunct(const Text& text) {
    Text res;
    size_t i = 0;
    while (i < text.size()) {
        char32_t c = text[i++];
        res += c;
        if (!isPunct(c)) continue;
        if (c == '.' && i + 1 < text.size() && text[i] == '.' && text[i + 1] == '.') {
            res += U"..";
        }
        while (i < text.size() && isPunct(text[i])) i++;
    }
    return res;
}

// Меняем только слова, которые начинаются со строчной буквы
Text fixCase(Text text) {
    bool startOfWord = true;
    bool fixWord = false;
    for (char32_t& c : text) {
        if (!isLetter(c) && !isDigit(c)) {
            startOfWord = true;
        } else if (startOfWord) {
            fixWord = isSmall(c);
            if (fixWord) c = upperLetter(c);
            startOfWord = false;
        } else if (fixWord) {
            c = lowerLetter(c);
        }
    }
    return text;
}

// Разбиваем вручную, знаки препинания в слова не входят
Words getWords(const Text& text) {
    Words words;
    Text word;
    for (char32_t c : text) {
        if (isLetter(c) || isDigit(c)) {
            word += c;
        } else if (!word.empty()) {
            words.push_back(word);
            word.clear();
        }
    }
    if (!word.empty()) words.push_back(word);
    return words;
}

// ================= ВЫБОРКИ =================

Text sortKey(Text w) {
    w = toLow(w);
    for (char32_t& c : w) {
        if (c == U'ё') c = U'ж';
        else if (c >= U'ж' && c <= U'я') c++;
    }
    return w;
}

// 1. Обратный порядок
void reverseWords(const Words& words) {
    int count = (int)words.size();
    cout << endl << "3.1. В обратном порядке:" << endl;
    for (int i = count - 1; i >= 0; i--) {
        cout << words[i] << " ";
    }
    cout << endl;
}

// 2. Алфавитный порядок (сортируем копию пузырьком)
void alphabetWords(const Words& words) {
    int count = (int)words.size();
    Words sorted = words;
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (sortKey(sorted[j]) > sortKey(sorted[j + 1])) {
                Text tmp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = tmp;
            }
        }
    }
    cout << endl << "3.2. В алфавитном порядке:" << endl;
    for (int i = 0; i < count; i++) {
        cout << sorted[i] << " ";
    }
    cout << endl;
}

// 3. Без цифр
void noDigits(const Words& words) {
    int count = (int)words.size();
    cout << endl << "3.3. Слова без цифр:" << endl;
    for (int i = 0; i < count; i++) {
        if (!hasDigit(words[i])) {
            cout << words[i] << " ";
        }
    }
    cout << endl;
}

// 4. С одинаковыми буквами
void sameLetters(const Words& words) {
    int count = (int)words.size();
    cout << endl << "3.4. Слова с одинаковыми буквами:" << endl;
    for (int i = 0; i < count; i++) {
        if (hasSameLetters(words[i])) {
            cout << words[i] << " ";
        }
    }
    cout << endl;
}

// 5. Первая буква встречается ещё раз
void repeatedFirst(const Words& words) {
    int count = (int)words.size();
    cout << endl << "3.5. Первая буква встречается ещё раз:" << endl;
    for (int i = 0; i < count; i++) {
        if (firstRepeats(words[i])) {
            cout << words[i] << " ";
        }
    }
    cout << endl;
}

// 6. Сначала только буквы, потом только цифры, потом смесь
void groupWords(const Words& words) {
    int count = (int)words.size();
    cout << endl << "3.6. Сначала буквы, потом цифры, потом смесь:" << endl;
    for (int i = 0; i < count; i++) {          // только буквы
        if (hasLetter(words[i]) && !hasDigit(words[i])) {
            cout << words[i] << " ";
        }
    }
    for (int i = 0; i < count; i++) {          // только цифры
        if (!hasLetter(words[i]) && hasDigit(words[i])) {
            cout << words[i] << " ";
        }
    }
    for (int i = 0; i < count; i++) {          // и буквы, и цифры
        if (hasLetter(words[i]) && hasDigit(words[i])) {
            cout << words[i] << " ";
        }
    }
    cout << endl;
}

// ================= ПРЕОБРАЗОВАНИЯ =================

// 1. Первая буква прописная
void capitalWords(const Words& words) {
    int count = (int)words.size();
    cout << endl << "4.1. Первая буква прописная:" << endl;
    for (int i = 0; i < count; i++) {
        cout << firstUp(words[i]) << " ";
    }
    cout << endl;
}

// 2. Количество символов в каждом слове
void wordLengths(const Words& words) {
    int count = (int)words.size();
    cout << endl << "4.2. Количество символов:" << endl;
    for (int i = 0; i < count; i++) {
        cout << words[i] << " - " << words[i].length() << endl;
    }
}

// 3. Удалить заданные символы
void deleteChars(const Words& words) {
    int count = (int)words.size();
    string line;
    cout << endl << "4.3. Какие буквы/цифры удалить? ";
    getline(cin, line);
    Text del = converter.from_bytes(line);
    cout << "Результат:" << endl;
    for (int i = 0; i < count; i++) {
        Text res = removeChars(words[i], del);
        if (!res.empty()) {                  
            cout << res << " ";
        }
    }
    cout << endl;
}

// 4. Цифры -> буквы
void replaceDigits(const Words& words) {
    int count = (int)words.size();
    cout << endl << "4.4. Цифры заменены на буквы:" << endl;
    for (int i = 0; i < count; i++) {
        cout << digitsToLetters(words[i]) << " ";
    }
    cout << endl;
}

// 5. Цифры в конец слова
void moveDigits(const Words& words) {
    int count = (int)words.size();
    cout << endl << "4.5. Цифры в конце слов:" << endl;
    for (int i = 0; i < count; i++) {
        cout << digitsToEnd(words[i]) << " ";
    }
    cout << endl;
}

// 6. Вертикально
void vertical(const Words& words) {
    int count = (int)words.size();
    cout << endl << "4.6. Вертикально:" << endl;
    for (int i = 0; i < count; i++) {
        for (int j = 0; j < (int)words[i].length(); j++) {
            cout << Text(1, words[i][j]) << endl;
        }
        cout << endl;                     
    }
}

// 7. Две или три колонки, выравнивание по правому краю
void columns(const Words& words) {
    int count = (int)words.size();
    int width = 0;
    for (const Text& w : words) {
        if ((int)w.size() > width) width = (int)w.size();
    }
    int cols;
    if (count <= 20) {
        cols = 2;
    } else {
        cols = 3;
    }
    cout << endl << "4.7. В " << cols << " колонки:" << endl;
    for (int i = 0; i < count; i++) {
        cout << string(width + 2 - words[i].size(), ' ') << words[i];
        if ((i + 1) % cols == 0 || i == count - 1) {
            cout << endl;                 
        }
    }
}

// ================= АЛГОРИТМЫ ПОИСКА (ПУНКТ 5) =================

// 1. Линейный (наивный) поиск
vector<int> naiveSearch(const Text& t, const Text& p) {
    vector<int> res;
    int n = t.length();
    int m = p.length();
    if (m == 0 || m > n) return res;

    for (int i = 0; i <= n - m; i++) {      
        int j = 0;
        while (j < m && t[i + j] == p[j]) { 
            j++;
        }
        if (j == m) {                      
            res.push_back(i);
        }
    }
    return res;
}

// 2. КМП (Кнут-Моррис-Пратт)
vector<int> kmpSearch(const Text& t, const Text& p) {
    vector<int> res;
    int n = t.length();
    int m = p.length();
    if (m == 0 || m > n) return res;

    // префикс-функция: pi[i] = длина самого длинного префикса образца

    vector<int> pi(m, 0);
    for (int i = 1; i < m; i++) {
        int k = pi[i - 1];
        while (k > 0 && p[i] != p[k]) {
            k = pi[k - 1];
        }
        if (p[i] == p[k]) {
            k++;
        }
        pi[i] = k;
    }
  
    int k = 0;                             
    for (int i = 0; i < n; i++) {
        while (k > 0 && t[i] != p[k]) {
            k = pi[k - 1];                 
        }
        if (t[i] == p[k]) {
            k++;
        }
        if (k == m) {                       
            res.push_back(i - m + 1);
            k = pi[k - 1];
        }
    }
    return res;
}

// 3. Бойер-Мур 
vector<int> bmSearch(const Text& t, const Text& p) {
    vector<int> res;
    int n = t.length();
    int m = p.length();
    if (m == 0 || m > n) return res;


    unordered_map<char32_t, int> last;
    for (int i = 0; i < m; i++) {
        last[p[i]] = i;
    }

    int s = 0;                              
    while (s <= n - m) {
        int j = m - 1;                      
        while (j >= 0 && p[j] == t[s + j]) {
            j--;
        }
        if (j < 0) {                      
            res.push_back(s);
            s++;
        } else {
            char32_t c = t[s + j];
            int pos = last.count(c) ? last[c] : -1;
            int shift = j - pos;
            if (shift < 1) shift = 1;       
            s += shift;
        }
    }
    return res;
}


void printPositions(string name, const vector<int>& r) {
    cout << name << " (" << r.size() << " шт.): ";
    for (int i = 0; i < (int)r.size(); i++) {
        cout << r[i] << " ";
    }
    cout << endl;
}


Text makeText(int n, int alphabet) {
    Text s = U"";
    for (int i = 0; i < n; i++) {
        s += (char32_t)('a' + rand() % alphabet);
    }
    return s;
}


using Search = vector<int> (*)(const Text&, const Text&);

double measure(Search search, const Text& t, const Text& p, vector<int>& res) {
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < 5; i++) {
        res = search(t, p);
    }
    auto finish = chrono::steady_clock::now();
    return chrono::duration<double, milli>(finish - start).count() / 5;
}

void compare(const Text& t, const Text& p) {
    vector<int> r1, r2, r3;
    double ms1 = measure(naiveSearch, t, p, r1);
    double ms2 = measure(kmpSearch, t, p, r2);
    double ms3 = measure(bmSearch, t, p, r3);

    bool same = (r1 == r2 && r2 == r3);

    cout << fixed << setprecision(5);
    cout << setw(9) << t.length() << setw(9) << p.length()
         << setw(11) << ms1 << setw(11) << ms2 << setw(11) << ms3
         << setw(10) << r1.size()
         << (same ? "   совпали" : "   РАЗНЫЕ!") << endl;
}

void speedTest() {
    cout << "Среднее за 5 запусков, мс" << endl;
    cout << "    Текст  Образец   Линейный        КМП        Б-М   Найдено   Позиции" << endl;
    int textSizes[] = {1000, 100000, 1000000};
    int patSizes[] = {3, 5, 10, 20, 100};
    for (int n : textSizes) {
        Text t = makeText(n, 26);
        for (int m : patSizes) {
            Text p = t.substr((n - m) / 2, m);
            compare(t, p);
        }
    }

    cout << "Много повторов, образец aaa...ab:" << endl;
    compare(Text(200000, 'a'), Text(999, 'a') + U"b");
}

void findText(const Text& clean) {
    string line;
    cout << "Введи подстроку для поиска с учётом регистра: ";
    getline(cin, line);
    Text sub = converter.from_bytes(line);
    if (sub.empty()) {
        cout << "Пустой образец" << endl;
        return;
    }
    vector<int> r1 = naiveSearch(clean, sub);
    vector<int> r2 = kmpSearch(clean, sub);
    vector<int> r3 = bmSearch(clean, sub);

    cout << "Позиции считаются с нуля" << endl;
    printPositions("Линейный  ", r1);
    printPositions("КМП       ", r2);
    printPositions("Бойер-Мур ", r3);

    if (r1 == r2 && r2 == r3) {
        cout << "Результаты всех трёх алгоритмов совпадают" << endl;
    } else {
        cout << "ОШИБКА: результаты разные!" << endl;
    }

}

// ИДЗ №7 ПАЛИНДРОМ 

bool isPalindrome(Text s) {
    int left = 0;                    
    int right = (int)s.length() - 1;      

    while (left < right) {
        if (!isLetter(s[left])) {    
            left++;
            continue;
        }
        if (!isLetter(s[right])) {    
            right--;
            continue;
        }
        if (lowerLetter(s[left]) != lowerLetter(s[right])) {
            return false;            
        }
        left++;
        right--;
    }
    return true;                     
}

// ================= MAIN =================

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    Text clean;
    Words words;
    string choice, line;
    while (true) {
        cout << endl << "1 - Ввести текст     2 - Прочитать input.txt" << endl;
        cout << "3 - Выборки слов     4 - Преобразования слов" << endl;
        cout << "5 - Поиск подстроки  6 - Сравнение скорости" << endl;
        cout << "7 - ИДЗ (палиндром)  0 - Выход" << endl;
        cout << "Твой выбор: ";
        if (!getline(cin, choice) || choice == "0") break;

        try {
            if (choice == "1" || choice == "2") {
                Text text;
                if (choice == "1") {
                    cout << "Вводи текст, в конце строки поставь точку:" << endl;
                    text = readText(cin);
                } else {
                    ifstream file("input.txt");
                    if (!file) {
                        cout << "Файл не открылся" << endl;
                        continue;
                    }
                    text = readText(file);
                }
                clean = fixCase(removePunct(removeSpaces(text)));
                words = getWords(clean);
                cout << "Текст после правки: " << clean << endl;
                cout << "Слов: " << words.size() << endl;
            } else if (choice == "6") {
                speedTest();
            } else if (choice == "7") {
                cout << "ИДЗ №7. Введи строку для проверки на палиндром: ";
                getline(cin, line);
                cout << (isPalindrome(converter.from_bytes(line)) ? "true" : "false") << endl;
            } else if (choice != "3" && choice != "4" && choice != "5") {
                cout << "Такого пункта нет" << endl;
            } else if (clean.empty()) {
                cout << "Сначала введи текст" << endl;
            } else if (choice == "5") {
                findText(clean);
            } else {
                string task;
                if (choice == "3") {
                    cout << "1 - Обратный порядок, 2 - По алфавиту, 3 - Без цифр" << endl;
                    cout << "4 - Повторы букв, 5 - Повтор первой, 6 - Группы, 0 - Все: ";
                    getline(cin, task);
                    if (task.size() != 1 || task[0] < '0' || task[0] > '6') {
                        cout << "Такого пункта нет" << endl;
                        continue;
                    }
                    if (task == "0" || task == "1") reverseWords(words);
                    if (task == "0" || task == "2") alphabetWords(words);
                    if (task == "0" || task == "3") noDigits(words);
                    if (task == "0" || task == "4") sameLetters(words);
                    if (task == "0" || task == "5") repeatedFirst(words);
                    if (task == "0" || task == "6") groupWords(words);
                } else {
                    cout << "1 - Заглавная буква, 2 - Длины, 3 - Удалить символы" << endl;
                    cout << "4 - Цифры в буквы, 5 - Цифры в конец, 6 - Вертикально" << endl;
                    cout << "7 - Колонки, 0 - Все: ";
                    getline(cin, task);
                    if (task.size() != 1 || task[0] < '0' || task[0] > '7') {
                        cout << "Такого пункта нет" << endl;
                        continue;
                    }
                    if (task == "0" || task == "1") capitalWords(words);
                    if (task == "0" || task == "2") wordLengths(words);
                    if (task == "0" || task == "3") deleteChars(words);
                    if (task == "0" || task == "4") replaceDigits(words);
                    if (task == "0" || task == "5") moveDigits(words);
                    if (task == "0" || task == "6") vertical(words);
                    if (task == "0" || task == "7") columns(words);
                }
            }
        } catch (const range_error&) {
            cout << "Ошибка кодировки. Используй UTF-8" << endl;
        }
    }
    return 0;
}
