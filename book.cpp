#include <iostream>
#include <fstream>

enum class BookStatus
{
    Available = 0,
    Loaden = 1
};

struct Book
{
    char title[100];
    char author[100];
    double price;
    BookStatus status;
};

void printBook(const Book& b)
{
    std::cout << "Title: " << b.title << std::endl;
    std::cout << "Author: " << b.author<< std::endl;
    std::cout << "Price: " << b.price<< std::endl;
    std::cout << "Status: " << (b.status == BookStatus::Available ? "Available" : "Loaned") << std::endl;
}

int main()
{
    int count;
    std::cout << "How many books do you want to load?" << std::endl;
    std::cin >> count;
    std::cin.ignore(1000, '\n');

    //тук заделяме памет за масива от книги
    Book* library = new Book[count];

    //използваме файл, от който искаме да четем (inputFileStream)
    std::ifstream inFile("library.txt");
    if(!inFile)
    {
        std::cerr << "Error: Could not open the file!" << std::endl;
        return 0;
    }
    
    for(int i = 0; i < count; i++)
    {
        int statusInt;
        std::cout << "Loading book " << i << "..." << std::endl;
        if(inFile >> library[i].title >> library[i].author >> library[i].price >> statusInt)
        {
            library[i].status = static_cast<BookStatus>(statusInt);
        }
    }
    inFile.close();

    std::cout << "tuk";

    double maxPrice;
    std::cout << "Enter the max price to filter: ";
    std::cin >> maxPrice;
    std::cout << std::endl;

    std::cout << "Books under " << maxPrice << " euro." << std::endl;

    for(int i = 0; i < count; i++)
    {
        const Book* current = &library[i];

        if(current->price <= maxPrice)
        {
            printBook(*current);
        }
    }

    delete[] library;

    return 0;
}