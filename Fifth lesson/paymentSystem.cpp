#include <iostream>
#include <string>

// Абстрактен базов клас
class PaymentMethod 
{
public:
    virtual void pay(double amount) const = 0; // Чисто виртуална функция
    
    // Виртуален "копи-конструктор" (Патърн за клониране)
    virtual PaymentMethod* clone() const = 0; 
    
    virtual ~PaymentMethod() 
    {
        std::cout << "Унищожен PaymentMethod\n";
    }
};

// Конкретен наследник 1: Кредитна карта
class CreditCard : public PaymentMethod 
{
private:
    std::string cardNumber;

public:
    CreditCard(const std::string& number) : cardNumber(number) {}

    void pay(double amount) const override 
    {
        std::cout << "Успешно плащане на $" << amount << " с Кредитна Карта (" << cardNumber << ").\n";
    }

    PaymentMethod* clone() const override 
    {
        return new CreditCard(*this);
    }

    ~CreditCard() override 
    {
        std::cout << "Унищожена CreditCard\n";
    }
};

// Конкретен наследник 2: PayPal
class PayPal : public PaymentMethod 
{
private:
    std::string email;

public:
    PayPal(const std::string& mail) : email(mail) {}

    void pay(double amount) const override 
    {
        std::cout << "Успешно плащане на $" << amount << " чрез PayPal акаунт: " << email << "\n";
    }

    PaymentMethod* clone() const override 
    {
        return new PayPal(*this);
    }

    ~PayPal() override 
    {
        std::cout << "Унищожен PayPal обект\n";
    }
};

// Глобална функция, демонстрираща динамично свързване (полиморфизъм)
void processTransaction(const PaymentMethod& method, double amount) 
{
    std::cout << "\n[Система] Обработка на трансакция...\n";
    method.pay(amount); // Тук се решава в runtime кое плащане да се извика
}

int main() 
{
    // Масив от указатели към базовия клас (Полиморфен контейнер)
    PaymentMethod* wallet[2];
    wallet[0] = new CreditCard("4000-1234-5678-9010");
    wallet[1] = new PayPal("student_fmi@uni-sofia.bg");

    // Обработка на плащанията
    processTransaction(*wallet[0], 150.50);
    processTransaction(*wallet[1], 45.00);

    // Демонстрация на виртуалния конструктор (clone)
    std::cout << "\n[Система] Клониране на разплащателен метод...\n";
    PaymentMethod* clonedMethod = wallet[0]->clone();
    processTransaction(*clonedMethod, 20.00);

    // Почистване на паметта (Благодарение на виртуалния деструктор всичко се чисти коректно)
    std::cout << "\n--- Освобождаване на паметта ---\n";
    delete wallet[0];
    delete wallet[1];
    delete clonedMethod;

    return 0;
}