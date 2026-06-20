#include <iostream>
#include <cstring>
#include <functional>
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <cstdint>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Енумерация за типовете контроли. Фиксираме размера на 1 байт (uint8_t),
// за да спестим място при запис във файла и да гарантираме крос-платформена еднаквост.
enum class ControlType : uint8_t {
    Label = 1,
    NumberInput = 2,
    RadioButton = 3,
    Panel = 4,
    Button = 5
};

// Помощна функция за дълбоко копиране на C-style низове (char*).
// Предотвратява споделянето на един и същ адрес в паметта между различни обекти.
char* copyString(const char* src) {
    if (!src) return nullptr;
    char* dst = new char[std::strlen(src) + 1];
    std::strcpy(dst, src);
    return dst;
}

// Сериализация на низ: Записва първо дължината (размера), а след това и суровите байтове.
// Позволява ни при четене да знаем точно колко символа да очакваме.
void writeString(std::ostream& os, const char* str) {
    size_t len = str ? std::strlen(str) : 0;
    os.write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) {
        os.write(str, len);
    }
}

// Десериализация на низ: Прочита дължината, заделя ТОЧНО толкова памет в хийпа (+1 за '\0')
// и прочита символите от файловия поток.
char* readString(std::istream& is) {
    size_t len = 0;
    is.read(reinterpret_cast<char*>(&len), sizeof(len));
    if (!is) throw std::runtime_error("Error reading string length.");
    
    if (len == 0) {
        return copyString("");
    }
    
    char* str = new char[len + 1];
    is.read(str, len);
    if (!is) {
        delete[] str; // Важно: предотвратяваме теч на памет при счупен поток
        throw std::runtime_error("Error reading string content.");
    }
    str[len] = '\0'; // Задължително поставяме нулев терминатор накрая
    return str;
}

// Шаблонни функции за четене и запис на POD (Plain Old Data) структури и примитивни типове.
// Записват паметта директно като байтове от RAM паметта на диска.
template<typename T>
void writePOD(std::ostream& os, const T& val) {
    os.write(reinterpret_cast<const char*>(&val), sizeof(T));
}

template<typename T>
T readPOD(std::istream& is) {
    T val;
    is.read(reinterpret_cast<char*>(&val), sizeof(T));
    if (!is) throw std::runtime_error("Error reading POD data.");
    return val;
}

class Panel;

// Абстрактен базов клас (Интерфейс)
class Control {
private:
    int id;
    char* name;          // Динамична памет (изисква управление!)
    char* helpMessage;   // Динамична памет (изисква управление!)
    bool enabled;

protected:
    // Капсулиран метод за проверка дали контролата е активна
    void checkEnabled() const {
        if (!enabled) {
            throw std::runtime_error("Operation not allowed: control is disabled.");
        }
    }

public:
    Control(int id, const char* name, const char* helpMessage = "")
        : id(id), name(nullptr), helpMessage(nullptr), enabled(true) {
        if (!name || std::strlen(name) == 0) {
            throw std::invalid_argument("Control name cannot be empty.");
        }
        this->name = copyString(name);
        this->helpMessage = copyString(helpMessage ? helpMessage : "");
    }

    // === RULE OF THREE (Правило на трите) ===
    // 1. Конструктор за копиране (Дълбоко копиране)
    Control(const Control& other) 
        : id(other.id), name(copyString(other.name)), helpMessage(copyString(other.helpMessage)), enabled(other.enabled) {}

    // 2. Оператор за присвояване (подсигурен срещу самоприсвояване и изключения)
    Control& operator=(const Control& other) {
        if (this != &other) {
            char* tempName = copyString(other.name);
            char* tempHelp = copyString(other.helpMessage);

            delete[] name; // Старата памет се чисти чак след успешен улов на новата
            delete[] helpMessage;

            name = tempName;
            helpMessage = tempHelp;
            enabled = other.enabled;
        }
        return *this;
    }

    // 3. Виртуален деструктор: ЗАДЪЛЖИТЕЛЕН за базови класове. 
    // Гарантирира, че при изтриване през базов указател (Control*), 
    // първо ще се извика деструкторът на производния клас (напр. Panel).
    virtual ~Control() {
        delete[] name;
        delete[] helpMessage;
    }

    // Гетъри
    int getId() const { return id; }
    bool isEnabled() const { return enabled; }
    const char* getName() const { return name; }
    const char* getHelpMessage() const { return helpMessage; }

    virtual void setEnabled(bool state) { enabled = state; }

    void setName(const char* newName) {
        checkEnabled();
        if (!newName || std::strlen(newName) == 0) throw std::invalid_argument("Name cannot be empty.");
        char* temp = copyString(newName);
        delete[] name;
        name = temp;
    }

    void setHelpMessage(const char* newHelp) {
        checkEnabled();
        char* temp = copyString(newHelp ? newHelp : "");
        delete[] helpMessage;
        helpMessage = temp;
    }

    // Чисто виртуални функции (Pure virtual functions). 
    // Правят класа абстрактен. Всеки наследник трябва задължително да ги имплементира.
    virtual void print(std::ostream& os) const = 0;
    virtual void store(std::ostream& os) const = 0;
    virtual void load(std::istream& is) = 0;
    virtual char* settings() const = 0; 
    
    // Виртуален конструктор (Прототип шаблон) - връща чисто нов динамичен обект-копие.
    virtual Control* clone() const = 0; 
    virtual ControlType getType() const = 0;

    // Споделени методи за сериализация на общата (базова) част на компонентите
    void storeBase(std::ostream& os) const {
        writePOD(os, getType()); // Първо типът, за да знаем какво четем по-късно
        writePOD(os, id);
        writeString(os, name);
        writeString(os, helpMessage);
        writePOD(os, enabled);
    }

    void loadBase(std::istream& is) {
        this->id = readPOD<int>(is);
        char* loadedName = readString(is);
        char* loadedHelp = nullptr;
        try {
            loadedHelp = readString(is);
        } catch (...) {
            delete[] loadedName;
            throw;
        }
        bool loadedEnabled = readPOD<bool>(is);

        delete[] name;
        delete[] helpMessage;

        name = loadedName;
        helpMessage = loadedHelp;
        enabled = loadedEnabled;
    }
};

// Декларация на Фабрична функция (Factory Method)
Control* createControlByType(ControlType type, int id);

// Компонент Текст/Етикет
class Label : public Control {
public:
    Label(int id, const char* name, const char* helpMessage = "")
        : Control(id, name, helpMessage) {}

    // Пример за Полиморфизъм и предефиниране на поведение:
    // Текстовите етикети в нашия GUI съгласно заданието не позволяват промяна на името.
    void setName(const char*) { throw std::runtime_error("Label does not allow changing name."); }
    void setHelpMessage(const char*) { throw std::runtime_error("Label does not allow changing help message."); }

    void print(std::ostream& os) const override {
        os << "[Label] ID: " << getId() << ", Name: " << getName() << " (" << (isEnabled() ? "Active" : "Inactive") << ")\n";
    }

    void store(std::ostream& os) const override { storeBase(os); }
    void load(std::istream& is) override { loadBase(is); }
    
    char* settings() const override { return copyString(""); }
    ControlType getType() const override { return ControlType::Label; }
    Control* clone() const override { return new Label(*this); } // Връща суров указател към ново копие
};

// Компонент за Числово въвеждане
class NumberInput : public Control {
private:
    int value;
    int minVal;
    int maxVal;

public:
    NumberInput(int id, const char* name, int initial, int minV, int maxV, const char* helpMessage = "")
        : Control(id, name, helpMessage), minVal(minV), maxVal(maxV) {
        if (minV > maxV) throw std::invalid_argument("Invalid range.");
        if (initial < minV || initial > maxV) throw std::invalid_argument("Initial value out of range.");
        value = initial;
    }

    void print(std::ostream& os) const override {
        os << "[NumberInput] ID: " << getId() << ", Name: " << getName() << ", Value: " << value 
           << " [" << minVal << "..." << maxVal << "]\n";
    }

    // Сериализация: Записва първо базата, после специфичните 3 цели числа
    void store(std::ostream& os) const override {
        storeBase(os);
        writePOD(os, value);
        writePOD(os, minVal);
        writePOD(os, maxVal);
    }

    void load(std::istream& is) override {
        loadBase(is);
        int v = readPOD<int>(is);
        int mi = readPOD<int>(is);
        int ma = readPOD<int>(is);
        // Валидация на бизнес логиката при зареждане от външен (потенциално модифициран) файл
        if (mi > ma || v < mi || v > ma) throw std::runtime_error("Invalid data for NumberInput.");
        value = v; minVal = mi; maxVal = ma;
    }

    char* settings() const override {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%d", value);
        return copyString(buf);
    }

    ControlType getType() const override { return ControlType::NumberInput; }
    Control* clone() const override { return new NumberInput(*this); }

    // Предефиниране на оператори за инкрементиране/декрементиране (Unary Operators)
    NumberInput& operator++() { checkEnabled(); if (value < maxVal) ++value; return *this; } // Префиксен
    NumberInput operator++(int) { checkEnabled(); NumberInput tmp(*this); ++(*this); return tmp; } // Постфиксен
    NumberInput& operator--() { checkEnabled(); if (value > minVal) --value; return *this; }
    NumberInput operator--(int) { checkEnabled(); NumberInput tmp(*this); --(*this); return tmp; }

    NumberInput& operator+=(int num) {
        checkEnabled();
        value = std::min(maxVal, std::max(minVal, value + num)); // Ограничаваме стойността в границите
        return *this;
    }
    NumberInput& operator-=(int num) { return *this += (-num); }

    // Оператор за кастване (Conversion operator) към int
    operator int() const { return value; }
};

// Нечленни бинарни оператори за събиране и изваждане
NumberInput operator+(NumberInput lhs, int rhs) { lhs += rhs; return lhs; }
NumberInput operator-(NumberInput lhs, int rhs) { lhs -= rhs; return lhs; }

// Компонент Меню с радио бутони (Контейнер от обекти Label с фиксиран лимит до 16 чрез статичен масив)
class RadioButton : public Control {
private:
    Label* labels[16]; // Заменяме вектора с фиксиран масив от сурови указатели съгласно ограничението (макс 16)
    size_t count;      // Текущ брой елементи в масива
    int selectedIndex;

    bool hasId(int id) const {
        for (size_t i = 0; i < count; ++i) {
            if (labels[i]->getId() == id) return true;
        }
        return false;
    }

    // Помощен метод за изчистване на паметта на елементите
    void clear() {
        for (size_t i = 0; i < count; ++i) {
            delete labels[i];
        }
        count = 0;
    }

public:
    RadioButton(int id, const char* name, const char* helpMessage = "")
        : Control(id, name, helpMessage), count(0), selectedIndex(-1) {
        for (size_t i = 0; i < 16; ++i) labels[i] = nullptr;
    }

    // === Реализация на Rule of Three за RadioButton ===
    RadioButton(const RadioButton& other) : Control(other), count(other.count), selectedIndex(other.selectedIndex) {
        for (size_t i = 0; i < count; ++i) {
            labels[i] = new Label(*other.labels[i]); // Клонираме всеки етикет
        }
        for (size_t i = count; i < 16; ++i) labels[i] = nullptr;
    }

    RadioButton& operator=(const RadioButton& other) {
        if (this != &other) {
            Control::operator=(other);
            clear();
            count = other.count;
            for (size_t i = 0; i < count; ++i) {
                labels[i] = new Label(*other.labels[i]);
            }
            selectedIndex = other.selectedIndex;
        }
        return *this;
    }

    ~RadioButton() override {
        clear();
    }

    void addLabel(const Label& label) {
        checkEnabled();
        if (count >= 16) throw std::runtime_error("RadioButton cannot exceed 16 labels.");
        if (hasId(label.getId())) throw std::runtime_error("Duplicate Label ID in RadioButton.");
        labels[count] = new Label(label);
        count++;
    }

    void removeLabel(int labelId) {
        checkEnabled();
        for (size_t i = 0; i < count; ++i) {
            if (labels[i]->getId() == labelId) {
                delete labels[i]; // Освобождаваме паметта
                
                // Изместваме елементите наляво, за да няма дупка в масива
                for (size_t j = i; j < count - 1; ++j) {
                    labels[j] = labels[j + 1];
                }
                labels[count - 1] = nullptr;
                count--;

                if (selectedIndex == static_cast<int>(i)) selectedIndex = -1;
                else if (selectedIndex > static_cast<int>(i)) --selectedIndex;
                return;
            }
        }
        throw std::runtime_error("Label ID not found.");
    }

    // Функция-оператор за симулиране на клик върху опция по нейното ID
    bool operator()(int labelId) {
        checkEnabled();
        for (size_t i = 0; i < count; ++i) {
            if (labels[i]->getId() == labelId) {
                selectedIndex = static_cast<int>(i);
                return true;
            }
        }
        return false;
    }

    void print(std::ostream& os) const override {
        os << "[RadioButton] ID: " << getId() << ", Name: " << getName() << "\n";
        for (size_t i = 0; i < count; ++i) {
            os << "   " << (static_cast<int>(i) == selectedIndex ? "[X] " : "[ ] ");
            labels[i]->print(os);
        }
    }

    void store(std::ostream& os) const override {
        storeBase(os);
        writePOD(os, selectedIndex);
        writePOD(os, count);
        for (size_t i = 0; i < count; ++i) {
            labels[i]->store(os);
        }
    }

    void load(std::istream& is) override {
        loadBase(is);
        int sel = readPOD<int>(is);
        size_t loadedCount = readPOD<size_t>(is);
        if (loadedCount > 16) throw std::runtime_error("Too many labels for RadioButton.");

        Label* tmpLabels[16] = { nullptr };
        size_t successfullyRead = 0;
        try {
            for (size_t i = 0; i < loadedCount; ++i) {
                ControlType ct = readPOD<ControlType>(is);
                if (ct != ControlType::Label) throw std::runtime_error("Expected Label type.");
                Label* l = new Label(0, "temp");
                l->loadBase(is);
                tmpLabels[i] = l;
                successfullyRead++;
            }
        } catch (...) {
            for (size_t i = 0; i < successfullyRead; ++i) delete tmpLabels[i];
            throw;
        }

        clear();
        count = loadedCount;
        for (size_t i = 0; i < count; ++i) {
            labels[i] = tmpLabels[i];
        }
        selectedIndex = sel;
    }

    char* settings() const override {
        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(count)) {
            return copyString(labels[selectedIndex]->getName());
        }
        return copyString("");
    }

    ControlType getType() const override { return ControlType::RadioButton; }
    Control* clone() const override { return new RadioButton(*this); }
};

// Композитен контейнер Панел - Използва РЪЧНО управляван динамичен масив от указатели (Control**)
class Panel : public Control {
private:
    Control** controls;  // Двоен указател: Сочи към масив от указатели в хийпа
    size_t size;         // Брой записани контроли в момента
    size_t capacity;     // Общ капацитет на заделения масив

    bool hasId(int id) const {
        for (size_t i = 0; i < size; ++i) {
            if (controls[i]->getId() == id) return true;
        }
        return false;
    }

    // Ръчно разширяване на динамичния масив (както работи std::vector вътрешно)
    void resize() {
        size_t newCapacity = capacity == 0 ? 2 : capacity * 2;
        Control** newControls = new Control*[newCapacity];
        
        for (size_t i = 0; i < size; ++i) {
            newControls[i] = controls[i];
        }
        
        delete[] controls; // Изтриваме стария масив (но пазим самите обекти, към които сочат указателите)
        controls = newControls;
        capacity = newCapacity;
    }

    void clear() {
        if (controls) {
            for (size_t i = 0; i < size; ++i) {
                delete controls[i]; // Изтрива реалния полиморфен обект
            }
            delete[] controls; // Изтрива самия масив от указатели
        }
        controls = nullptr;
        size = 0;
        capacity = 0;
    }

public:
    Panel(int id, const char* name, const char* helpMessage = "")
        : Control(id, name, helpMessage), controls(nullptr), size(0), capacity(0) {}

    // === Имплементация на Rule of Three за Panel ===
    Panel(const Panel& other) : Control(other), size(other.size), capacity(other.capacity) {
        if (capacity > 0) {
            controls = new Control*[capacity];
            for (size_t i = 0; i < size; ++i) {
                controls[i] = other.controls[i]->clone(); // Дълбоко полиморфно клониране
            }
        } else {
            controls = nullptr;
        }
    }

    Panel& operator=(const Panel& other) {
        if (this != &other) {
            Control::operator=(other);
            clear();
            size = other.size;
            capacity = other.capacity;
            if (capacity > 0) {
                controls = new Control*[capacity];
                for (size_t i = 0; i < size; ++i) {
                    controls[i] = other.controls[i]->clone();
                }
            }
        }
        return *this;
    }

    ~Panel() override {
        clear();
    }

    // Полиморфно разпространение на състоянието (Cascade effect):
    void setEnabled(bool state) override {
        Control::setEnabled(state);
        for (size_t i = 0; i < size; ++i) {
            controls[i]->setEnabled(state);
        }
    }

    // Добавяне на контрола: Прави клониран запис
    Panel& operator+=(const Control& control) {
        checkEnabled();
        if (hasId(control.getId())) throw std::runtime_error("Duplicate ID in panel.");
        if (size >= capacity) {
            resize();
        }
        controls[size] = control.clone();
        size++;
        return *this;
    }

    // Премахване на контрола по ID и изместване на масива
    Panel& operator-=(int controlId) {
        checkEnabled();
        for (size_t i = 0; i < size; ++i) {
            if (controls[i]->getId() == controlId) {
                delete controls[i]; // Първо трием обекта
                
                // Запълваме празнотата в динамичния масив
                for (size_t j = i; j < size - 1; ++j) {
                    controls[j] = controls[j + 1];
                }
                size--;
                return *this;
            }
        }
        throw std::runtime_error("Control ID not found.");
    }

    // Оператор [] за бърз достъп по ID чрез класически индексен for-цикъл
    Control& operator[](int controlId) {
        for (size_t i = 0; i < size; ++i) {
            if (controls[i]->getId() == controlId) return *controls[i];
        }
        throw std::out_of_range("Non-existent ID.");
    }

    const Control& operator[](int controlId) const {
        for (size_t i = 0; i < size; ++i) {
            if (controls[i]->getId() == controlId) return *controls[i];
        }
        throw std::out_of_range("Non-existent ID.");
    }

    void print(std::ostream& os) const override {
        os << "[Panel] ID: " << getId() << ", Name: " << getName() << " {\n";
        for (size_t i = 0; i < size; ++i) {
            controls[i]->print(os); // Късно свързване (Late binding)
        }
        os << "}\n";
    }

    void store(std::ostream& os) const override {
        storeBase(os);
        writePOD(os, size);
        for (size_t i = 0; i < size; ++i) {
            controls[i]->store(os);
        }
    }

    void load(std::istream& is) override {
        loadBase(is);
        size_t loadedSize = readPOD<size_t>(is);
        
        // Създаваме временна структура от сурови масиви за безопасност при грешки
        Control** tmpControls = new Control*[loadedSize];
        size_t successfullyRead = 0;

        try {
            for (size_t i = 0; i < loadedSize; ++i) {
                ControlType ct = readPOD<ControlType>(is);
                Control* ctrl = createControlByType(ct, 0); 
                ctrl->load(is); 
                tmpControls[i] = ctrl;
                successfullyRead++;
            }
        } catch (...) {
            for (size_t i = 0; i < successfullyRead; ++i) delete tmpControls[i];
            delete[] tmpControls;
            throw;
        }

        clear();
        controls = tmpControls;
        size = loadedSize;
        capacity = loadedSize;
    }

    // Метод за конкатенация на низовете през класически масив от указатели
    char* settings() const override {
        if (size == 0) return copyString("");

        char** individualSettings = new char*[size];
        size_t totalLen = 0;
        
        for (size_t i = 0; i < size; ++i) {
            individualSettings[i] = controls[i]->settings();
            totalLen += std::strlen(individualSettings[i]);
        }
        
        totalLen += (size - 1) + 1; // За знаците '|' и нулевия терминатор
        char* result = new char[totalLen];
        result[0] = '\0';

        for (size_t i = 0; i < size; ++i) {
            std::strcat(result, individualSettings[i]);
            if (i + 1 < size) {
                std::strcat(result, "|");
            }
            delete[] individualSettings[i]; // Почистваме заделената памет навреме
        }
        
        delete[] individualSettings; // Чистим самия помощен масив
        return result;
    }

    ControlType getType() const override { return ControlType::Panel; }
    Control* clone() const override { return new Panel(*this); }
};

// Нечленни оператори за Панел
Panel operator+(const Panel& p, const Control& c) { 
    Panel result(p);
    result += c;    
    return result;
}
Panel operator-(const Panel& p, int id) { 
    Panel result(p);
    result -= id;
    return result;
}

// Компонент Бутон с прикачено функционално действие (Callback Action)
class Button : public Control {
public:
    using ActionType = std::function<void(const char*, Panel*)>;

private:
    ActionType action;
    Panel* parentPanel;

public:
    Button(int id, const char* name, ActionType act = nullptr, Panel* parent = nullptr, const char* helpMessage = "")
        : Control(id, name, helpMessage), action(act), parentPanel(parent) {}

    void setParentPanel(Panel* parent) { parentPanel = parent; }

    void operator()() {
        checkEnabled();
        if (action) {
            action(getName(), parentPanel);
        }
    }

    void print(std::ostream& os) const override {
        os << "[Button] ID: " << getId() << ", Name: " << getName() 
           << (action ? " (Has Action)" : " (No Action)") << "\n";
    }

    void store(std::ostream& os) const override { storeBase(os); }
    void load(std::istream& is) override {
        loadBase(is);
        action = nullptr;      // Ламбда изразите не се записват във файл!
        parentPanel = nullptr; // Пресъздава се в RAM паметта след зареждане.
    }

    char* settings() const override {
        const char* suffix = action ? " (has action)" : " (no action)";
        size_t len = std::strlen(getName()) + std::strlen(suffix) + 1;
        char* res = new char[len];
        std::strcpy(res, getName());
        std::strcat(res, suffix);
        return res;
    }

    ControlType getType() const override { return ControlType::Button; }
    Control* clone() const override { return new Button(*this); }
};

// Фабричен метод
Control* createControlByType(ControlType type, int id) {
    switch (type) {
        case ControlType::Label:       return new Label(id, "Temp");
        case ControlType::NumberInput: return new NumberInput(id, "Temp", 0, 0, 0);
        case ControlType::RadioButton: return new RadioButton(id, "Temp");
        case ControlType::Panel:       return new Panel(id, "Temp");
        case ControlType::Button:      return new Button(id, "Temp");
        default: throw std::runtime_error("Unknown control type.");
    }
}

// Клас Диалог
class Dialog {
private:
    Panel rootPanel;
public:
    Dialog(const Panel& panel) : rootPanel(panel) {}
    Panel& getPanel() { return rootPanel; }
    void display() const { rootPanel.print(std::cout); }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <binary_file>\n";
        return 1;
    }

    const char* filename = argv[1];
    std::remove(filename); 

    Panel loadedPanel(100, "RootMainPanel");

    {
        std::ifstream testFile(filename, std::ios::binary);
        if (!testFile) {
            std::cerr << "File missing. Generating base config file...\n";
            try {
                Panel seedPanel(100, "ConfigurationPanel");
                Label title(1, "Enter Age:");
                NumberInput ageInput(2, "Age", 24, 0, 120);
                seedPanel += title;
                seedPanel += ageInput;
                
                std::ofstream outFile(filename, std::ios::binary);
                if (!outFile) throw std::runtime_error("Cannot create file for writing.");
                seedPanel.store(outFile);
                outFile.flush();
                outFile.close();
            } catch (const std::exception& ex) {
                std::cerr << "Error writing file: " << ex.what() << "\n";
                return 1;
            }
        }
    }

    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile) {
        std::cerr << "Critical error: File cannot be opened for reading.\n";
        return 1;
    }

    try {
        ControlType ct = readPOD<ControlType>(inFile);
        if (ct != ControlType::Panel) throw std::runtime_error("File does not contain a Panel.");
        
        loadedPanel.loadBase(inFile);
        
        size_t count = readPOD<size_t>(inFile);
        for (size_t i = 0; i < count; ++i) {
            ControlType childType = readPOD<ControlType>(inFile);
            Control* ctrl = createControlByType(childType, 0); 
            
            try {
                ctrl->load(inFile); 
                loadedPanel += *ctrl; 
                delete ctrl; // Освобождаваме временния суров указател незабавно!
            } catch (...) {
                delete ctrl;
                throw;
            }
        }
        inFile.close();
    } catch (const std::exception& ex) {
        std::cerr << "Parsing problem: " << ex.what() << "\n";
        return 1;
    }

    Dialog dialog(loadedPanel);
    Panel& mainPanel = dialog.getPanel();

    auto okAction = [](const char*, Panel* panel) {
        if (panel) {
            char* configStr = panel->settings();
            std::cout << "\n--- [OK] Current Settings: ---\n" << configStr << "\n-----------------------------\n";
            delete[] configStr;
        }
    };

    auto cancelAction = [filename](const char*, Panel* panel) {
        if (panel) {
            std::cout << "\n--- [Cancel] Saving and exiting... ---\n";
            try {
                panel->operator-=(9991);
                panel->operator-=(9992);
                
                std::ofstream outFile(filename, std::ios::binary);
                panel->store(outFile);
                std::cout << "Interface saved successfully.\n";
            } catch (const std::exception& e) {
                std::cerr << "Critical error on save: " << e.what() << "\n";
            }
            std::exit(0);
        }
    };

    bool hasOk = false, hasCancel = false;
    try { mainPanel[9991]; hasOk = true; } catch(...) {}
    try { mainPanel[9992]; hasCancel = true; } catch(...) {}

    if (!hasOk) {
        Button okButton(9991, "OK", okAction, &mainPanel);
        mainPanel += okButton;
    } else {
        dynamic_cast<Button&>(mainPanel[9991]).setParentPanel(&mainPanel);
    }

    if (!hasCancel) {
        Button cancelButton(9992, "Cancel", cancelAction, &mainPanel);
        mainPanel += cancelButton;
    } else {
        dynamic_cast<Button&>(mainPanel[9992]).setParentPanel(&mainPanel);
    }

    std::cout << "\nLoaded interface:\n";
    dialog.display();

    std::cout << "\n[Simulation] Pressing OK:\n";
    try {
        dynamic_cast<Button&>(mainPanel[9991])(); 
    } catch (const std::exception& e) {
        std::cout << "Button OK execution failed: " << e.what() << "\n";
    }

    try {
        NumberInput& input = dynamic_cast<NumberInput&>(mainPanel[2]);
        input++; 
        std::cout << "\n[Change] Value increased.\n";
    } catch(...) {}

    std::cout << "\n[Simulation] Pressing Cancel:\n";
    try {
        dynamic_cast<Button&>(mainPanel[9992])();
    } catch (...) {
        std::cout << "Alternative exit...\n";
    }

    return 0;
}