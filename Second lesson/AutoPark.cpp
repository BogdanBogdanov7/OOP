#include <iostream>
#include <string>

class Vehicle
{
protected:
    char* brand; //може да се използва от наследниците
public:
    Vehicle(const char* brand)
    {
        this->brand = new char[strlen(brand) + 1];
        strcpy(this->brand, brand);
    }

    virtual void drive() const = 0;

    virtual ~Vehicle()
    {
        delete[] brand;
    }
};

class Truck : public Vehicle
{
private:
    double loadCapacity;
public:
    Truck(const char* brand, double loadCapacity) : Vehicle(brand)
    {
        this->loadCapacity = loadCapacity;
    }

    void setLoadCapacity(double loadCapacity)
    {
        if(loadCapacity > 0)
        {
            this->loadCapacity = loadCapacity;
        }
    }

    double getLoadCapacity() const
    {
        return this->loadCapacity;
    }

    void drive() const override
    {
        std::cout << "Truck " << brand << " carries " << loadCapacity << "tons." << std::endl;
    }
};

int main()
{
    try
    {
        Vehicle* myVehicle = new Truck("Volvo", 25.5);
        myVehicle->drive();
    }
    catch(const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
}