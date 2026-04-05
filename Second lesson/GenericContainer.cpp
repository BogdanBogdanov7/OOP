#include <iostream>
#include <cstring>
#include <stdexcept>

template <typename T>
class Box
{
private:
    T* data;
public:
    explicit Box(T value) : data(new T(value)) {}

    //RULE OF 5
    Box(const Box& other) : data(new T(*other.data)) {} //copy constructor

    Box(Box&& other) noexcept : data(other.data) //move конструктор
    {
        other.data = nullptr;
    }

    Box& operator=(Box&& other) noexcept //оператор '=' без копиране
    { 
        if (this != &other) 
        {
            delete data;
            data = other.data;
            other.data = nullptr;s
        }s
        return *this;
    }

    T getValue() const
    {
        if(!data)
        {
            throw std::runtime_error("Trying to read from an empty box");
        }
        return *data;
    }

    ~Box()
    {
        delete data;
    }
};

template <>
class Box<const char*>
{
private:
    char* data;
public:
    explicit Box(const char* value)
    {
        if(value)
        {
            data = new char[strlen(value) + 1];
            strcpy(data, value);
        }
        else
        {
            data = nullptr;
        }
    }
    ~Box() 
    {
        delete[] data;
    }

    Box(const Box& other)
    {
        data = new char[strlen(other.data) + 1];
        strcpy(data, other.data);
    }

    const char* getValue() const
    {
        return data;
    }
};