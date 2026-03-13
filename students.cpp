#include <iostream>
#include <fstream>
#include <limits>

struct Student
{
    char name[100];
    int age;
    double grade;
};

int main()
{
    std::cout << "How many students: ";
    int count;
    std::cin >> count;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::fstream file("students.bin", std::ios::binary | std::ios::out);
    std::cout << std::endl;

    Student s;
    for(int i = 0; i < count; i++)
    {
        std::cout << "Student " << i + 1 << std::endl;

        std::cout << "Name: ";
        std::cin.getline(s.name, 100);

        std::cout << "Age: ";
        std::cin >> s.age;

        std::cout << "Grade: ";
        std::cin >> s.grade;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        file.write((char*)&s, sizeof(Student));
    }
    file.close();

    //прочитане на втория студент
    std::fstream file2("students.bin", std::ios::binary | std::ios::in);
    file2.seekg(1 * sizeof(Student), std::ios::beg); //втори студент -> първи индекс
    file2.read((char*)&s, sizeof(Student));

    std::cout << "Second student: " << std::endl;
    
    std::cout << "Name: " << s.name;
    std::cout << std::endl;

    std::cout << "Age: " << s.age;
    std::cout << std::endl;;

    std::cout << "Grade: " << s.grade;
    std::cout << std::endl;

    if(count >= 3)
    {
        file2.seekg(2 * sizeof(Student), std::ios::beg);
        file2.read((char*)&s, sizeof(Student));

        std::cout << "Enter the new grade for the third student" << std::endl;
        std::cin >> s.grade;

        file2.seekp(2 * sizeof(Student), std::ios::beg);
        file2.write((char*)&s, sizeof(Student));
    }
    else
    {
        std::cout << "There is not a third student" << std::endl;
    }
    file2.close();
    
    return 0;
}