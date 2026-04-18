#include <iostream>
#include <fstream>
#include <istream>
#include <cstring>

class ElectricAppliance
{
private:
    char* description;
    char* brand;
    double power;

    bool isPluggedIn;
    char* location;
    bool isActive;

    const unsigned int serialNumber;
    static unsigned int nextID;

    char* copyStr(const char* str)
    {
        if(!str)
        {
            return nullptr;
        }
        char* dest = new char[strlen(str) + 1];
        strcpy(dest, str);
        return dest;
    }

public:
    //main constructor
    ElectricAppliance(const char* desc, const char* br, double pow) : power(pow), isPluggedIn(false), location(nullptr) ,isActive(false), serialNumber(nextID++)
    {
        description = copyStr(desc);
        brand = copyStr(br);
    }
    ~ElectricAppliance()
    {
        delete[] description;
        delete[] brand;
        delete[] location;
    }

    ElectricAppliance(const ElectricAppliance& other) : serialNumber(nextID++)
    {
        description = copyStr(other.description);
        brand = copyStr(other.brand);
        power = other.power;

        isPluggedIn = false;
        isActive = false;
        location = nullptr;
    }

    ElectricAppliance& operator=(const ElectricAppliance& other)
    {
        if(this != &other)
        {
            delete[] description;
            delete[] brand;
            delete[] location;

            description = copyStr(other.description);
            brand = copyStr(other.brand);
            power = other.power;

            isPluggedIn = other.isPluggedIn;
            isActive = other.isActive;
            location = copyStr(other.location);
        }
        return *this;
    }

    void setDescription(const char* desc)
    {
        if(desc && strlen(desc) > 0)
        {
            delete[] description;
            description = copyStr(desc);
        }
    }

    void setBrand(const char* br)
    {
        if(br && strlen(br) > 0)
        {
            delete[] brand;
            brand = copyStr(br);
        }
    }

    void setPower(double p)
    {
        if(isPluggedIn == false && p > 0)
        {
            power = p;
        }
        else
        {
            std::cout << "You cannot change the power!" << std::endl;
        }
    }

    void plugIn(const char* loc)
    {
        isPluggedIn = true;
        delete[] location;
        location = copyStr(loc);
    }

    void unplug()
    {
        isPluggedIn = false;
        isActive = false;
        delete[] location;
        location = nullptr;
    }

    void turnOn()
    {
        if(isPluggedIn)
        {
            isActive = true;
        }
        else
        {
            std::cout << "The appliance is not plugged in the network!" << std::endl;
        }
    }

    void turnOff()
    {
        isActive = false;
    }

    const char* getDescription() const
    {
        return description;
    }
    const char* getBrand() const
    {
        return brand;
    }

    double getPower() const
    {
        return power;
    }

    bool getIsPluggedIn() const
    {
        return isPluggedIn;
    }

    const char* getLocation() const
    {
        return location;
    }

    bool getIsActive() const
    {
        return isActive;
    }

    unsigned int getSerialNumber() const
    {
        return serialNumber;
    }
    //std::cout << a
    friend std::ostream& operator<<(std::ostream& os, const ElectricAppliance& obj)
    {
        os << "Brand: " << obj.brand << " . Description: " << obj.description << " . Power: " << obj.power << std::endl;
        os << "Status: " << (obj.isPluggedIn ? "plugged in at " : "unplugged") << (obj.location ? obj.location : "") << (obj.isActive ? " ON" : " OFF") << std::endl;
        os << "Serial Number: " << obj.serialNumber << std::endl;
        return os;
    }

    friend std::istream& operator>>(std::istream& is, ElectricAppliance& obj)
    {
        char tempDesc[256], tempBrand[256];
        double tempPower;

        std::cout << "Enter brand name: ";
        is >> tempBrand;

        std::cout << "Enter description: ";
        is >> tempDesc;

        std::cout << "Enter power: ";
        is >> tempPower;

        obj.setBrand(tempBrand);
        obj.setDescription(tempDesc);

        obj.unplug();
        obj.power = tempPower;

        return is;
    }
};

unsigned int ElectricAppliance::nextID = 1000;

class Splitter
{
private:
    const int numSocket;
    double maxCurrent;
    bool isBurned;
    ElectricAppliance** sockets;
public:
    Splitter(int n, double maxA) : numSocket(n), maxCurrent(maxA), isBurned(false)
    {
        sockets = new ElectricAppliance*[numSocket];
        for(int i = 0; i < numSocket; i++)
        {
            sockets[i] = nullptr;
        }
    }
    ~Splitter()
    {
        for(int i = 0; i < numSocket; i++)
        {
            delete sockets[i];
        }
        delete[] sockets;
    }
    Splitter(const Splitter& other) : numSocket(other.numSocket), maxCurrent(other.maxCurrent), isBurned(false)
    {
        sockets = new ElectricAppliance*[numSocket];
        for(int i = 0; i < numSocket; i++)
        {
            sockets[i] = nullptr;
        }
    }
    Splitter& operator=(const Splitter& other)
    {
        if(this != &other)
        {
            for(int i = 0; i < numSocket; i++)
            {
                delete sockets[i];
            }
            delete[] sockets;
        }

        maxCurrent = other.maxCurrent;
        sockets = new ElectricAppliance*[numSocket];
        for(int i = 0; i < numSocket; i++)
        {
            sockets[i] = nullptr;
        }

        return *this;
    }

    bool plugInAppliance(ElectricAppliance* app)
    {
        if(isBurned)
        {
            return false;
        }

        for(int i = 0; i < numSocket; i++)
        {
            if(sockets[i] == nullptr)
            {
                sockets[i] = app;
                return true;
            }
        }
        return false;
    }

    bool unplugAppliance(const unsigned int serialNumber)
    {
        for(int i = 0; i < numSocket; i++)
        {
            if(sockets[i]->getSerialNumber() == serialNumber && sockets[i] != nullptr)
            {
                sockets[i]->unplug();

                delete sockets[i];
                sockets[i] = nullptr;

                return true;
            }
        }
        return false;
    }

    void checkCurrent()
    {
        double currentA = 0;
        for(int i = 0; i < numSocket; i++)
        {
            if(sockets[i] != nullptr && sockets[i]->getIsActive())
            {
                currentA += sockets[i]->getPower();
            }
        }

        if(currentA > maxCurrent)
        {
            isBurned = true;
            for(int i = 0; i < numSocket; i++)
            {
                if(sockets[i] != nullptr)
                {
                    sockets[i]->unplug();
                    delete sockets[i];
                    sockets[i] = nullptr;
                }
            }
        }
    }

    void printStatus() const
    {
        std::cout << "Number of sockets: " << numSocket << std::endl;
        std::cout << "Max current: " << maxCurrent << std::endl;

        double currentUsedA = 0;
        int occupiedSockets = 0;

        for(int i = 0; i < numSocket; i++)
        {
            if(sockets[i] != nullptr)
            {
                occupiedSockets++;
                if(sockets[i]->getIsActive())
                {
                    currentUsedA += sockets[i]->getPower();
                }
            }
        }

        std::cout << "Currently used Ampers: " << currentUsedA << std::endl;
        std::cout << "Current state: " << (isBurned ? "burned" : "working") << std::endl;
        std::cout << "Turned on appliances: " << occupiedSockets << " from " << numSocket << "available." << std::endl;

        for(int i = 0; i < numSocket; i++)
        {
            std::cout << "Socket: " << i;
            if(sockets[i] != nullptr)
            {
                std::cout << *sockets[i] << std::endl;
            }
            else
            {
                std::cout << "Free" << std::endl;
            }
        }
    }

    void activateAll()
    {
        double total = 0;
        for(int i = 0; i < numSocket; i++)
        {
            if(sockets[i])
            {
                sockets[i]->turnOn();
                total += sockets[i]->getPower();
            }
        }
        if(total > maxCurrent)
        {
            isBurned = true;
            for(int i = 0; i < numSocket; i++)
            {
                if(sockets[i])
                {
                    sockets[i]->unplug();
                    delete sockets[i];
                    sockets[i] = nullptr;
                }
            }
        }
    }
};

int main()
{
    int N;
    double L;

    std::cout << "Enter max sockets and max current: ";
    std::cin >> N >> L;

    Splitter s1(N, L);

    std::ifstream file("appliances.txt");
    if(!file)
    {
        throw std::invalid_argument("No such file.");
        return 0;
    }

    const int MAX_APPS = 200;
    ElectricAppliance* appliances[MAX_APPS];
    int appCount = 0;

    char desc[256], brand[256];
    double power;

    while(appCount < MAX_APPS && file >> brand >> desc >> power)
    {
        appliances[appCount++] = new ElectricAppliance(desc, brand, power);
    }
    file.close();

    for(int i = 0; i < N; i++)
    {
        if(i < appCount)
        {
            s1.plugInAppliance(appliances[i]);
            appliances[i] = nullptr;
        }
        else
        {
            if(appCount > 0)
            {
                s1.plugInAppliance(new ElectricAppliance(*appliances[0]));
            }
        }
    }

    std::cout << "Before activating" << std::endl;
    s1.printStatus();

    std::cout << "Activating" << std::endl;
    s1.activateAll();
    s1.printStatus();

    for(int i = 0; i < appCount; i++)
    {
        delete appliances[i];
    }

    return 0;
}