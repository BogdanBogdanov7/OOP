#include <iostream>
#include <stdexcept>

class Fraction
{
private:
    int num;
    int denom;

    int gcd(int a, int b)
    {
        return b == 0 ? abs(a) : gcd(b, a % b);
    }

    void simplify()
    {
        if(denom == 0)
        {
            throw std::invalid_argument("Denom cannot be 0!");
        }
        int g = gcd(num, denom);
        num /= g;
        denom /= g;
        if(denom < 0)
        {
            num = -num;
            denom = -denom;
        }
    }

public:
    Fraction(int n = 0, int d = 1) : num(n), denom(d)
    {
        simplify();
    }

    //оператор за сравнение
    bool operator==(const Fraction& other) const
    {
        return (this->num == other.num) && (this->denom == other.denom);
    }

    //префиксно ++ (++f)
    Fraction& operator++()
    {
        num += denom;
        simplify();
        return *this;
    }

    //постфиксно ++ (f++)
    Fraction operator++(int)
    {
        Fraction old = *this; //запазваме старото състояние
        num += denom;
        simplify();
        return old; //връщаме копие на старото състояние, тъй като постфиксното ++ работи след като се извърши итерация, а не веднага (като префиксното)
    }

    //оператор << за изход
    friend std::ostream& operator<<(std::ostream& os, const Fraction& f)
    {
        os << f.num << "/" << f.denom;
        return os;
    }
};

int main()
{
    try
    {
        Fraction f1(2, 4); //автоматично се съкращава на 1/2
        Fraction f2(1, 2);

        if(f1 == f2)
        {
            std::cout << f1 << " is equal to " << f2 << std::endl;
        }

        std::cout << "Before postfix: " << f1 << std::endl;
        std::cout << "During postfix: " << f1++ << std::endl;
        std::cout << "After postfix: " << f1 << std::endl;
        std::cout << "During prefix: " << ++f1 << std::endl;
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
    }
    return 0;
}