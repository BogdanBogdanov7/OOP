#include <iostream>
#include <cstring>

class Employee
{
protected:
    char* name;
    double salary;

    void copyName(const char* src)
    {
        if(src != nullptr)
        {
            this->name = new char[strlen(src) + 1];
            strcpy(this->name, src);
        }
        else
        {
            this->name = new char[1];
            this->name[0] = '\0';
        }
    }

public:
    Employee(const char* n, double s) : salary(s)
    {
        copyName(n);
    }

    Employee(const Employee& other) : salary(other.salary)
    {
        copyName(other.name);
    }

    // Оператор за присвояване (Copy Assignment)
    Employee& operator=(const Employee& other) {
        if (this != &other) {
            delete[] this->name; // Изчистваме старата памет
            this->salary = other.salary;
            copyName(other.name);
        }
        return *this;
    }

    // ВИРТУАЛЕН Деструктор - освобождава паметта коректно
    virtual ~Employee() 
    {
        std::cout << "[Деструктор Base] Employee \"" << this->name << "\" е пред унищожаване.\n";
        delete[] this->name;
    }

    // Оператор за преобразуване
    explicit operator double() const {
        return salary;
    }
};

class Manager : public Employee
{
private:
    double bonus;

public:
    // Конструкторът на Derived извиква конструктора на Base в инициализиращия списък
    Manager(const char* n, double s, double b) : Employee(n, s), bonus(b) 
    {
        std::cout << "[Конструктор Derived] Manager е създаден над Employee.\n";
    }

    ~Manager() override 
    {
        std::cout << "[Деструктор Derived] Manager е пред изтриване.\n";
    }

    // Предефинираме оператора за преобразуване, за да включим и бонуса
    explicit operator double() const 
    {
        return salary + bonus; // Имаме директен достъп до salary, защото е protected в Base
    }
};

int main()
{
    std::cout << "--- 1. Създаване на обект Manager в динамичен блок ---\n";
    {
        Manager m("Богдан", 3000.0, 1500.0);
        
        // Тестване на операторите за преобразуване
        std::cout << "\nЗаплата като double (чрез upcasting към Employee): " 
                  << double(static_cast<Employee>(m)) << " лв.\n";
                  
        std::cout << "Общ доход на мениджъра като double (заплата + бонус): " 
                  << double(m) << " лв.\n\n";
        
        std::cout << "--- 2. Излизане от блока (Унищожаване на обекта) ---\n";
    }
    // Тук се вижда перфектно редът на деструкторите: първо Derived, после Base.

    return 0;
}