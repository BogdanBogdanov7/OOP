#include <iostream>
#include <fstream>
#include <cstring>

static int CURRENT_BOOK_INSTANCES = 0;
static int TOTAL_ID_COUNTER = 1;

class Book
{
    char* name;
    char* author;
    unsigned int pages;
    char id[14];

    int shelf_index = -1;
    int position_on_shelf = -1;

    void safeSet(char*& member, const char* newValue)
    {
        if(!newValue || strlen(newValue) == 0)
        {
            return;
        }

        char* temp = new char[strlen(newValue) + 1];
        strcpy(temp, newValue);
        delete[] member;
        member = temp;
    }

    void generateID()
    {
        int num = TOTAL_ID_COUNTER++;
        strcpy(id, "IS-INF-");
        id[7] = (num / 1000) % 10 + '0';
        id[8] = (num / 100) % 10 + '0';
        id[9] = (num / 10) % 10 + '0';
        id[10] = num % 10 + '0';
        id[11] = '\0';
    }
public:
    //main constructor
    Book(const char* n, const char* a, int p) : name(nullptr), author(nullptr), pages(p)
    {
        if(!n || !a || strlen(n) == 0 || strlen(a) == 0)
        {
            throw "Invalid data!";
        }
        if(CURRENT_BOOK_INSTANCES >= 500)
        {
            throw "Book limit reached!";
        }

        name = new char[strlen(n) + 1];
        strcpy(name, n);

        author = new char[strlen(a) + 1];
        strcpy(author, a);

        generateID();
        CURRENT_BOOK_INSTANCES++;
    }

    //copy constructor
    Book(const Book& other) : name(nullptr), author(nullptr), pages(other.pages)
    {
        if(CURRENT_BOOK_INSTANCES >= 500)
        {
            throw "Book limit reached!";
        }

        name = new char[strlen(other.name) + 1];
        strcpy(name, other.name);

        author = new char[strlen(other.author) + 1];
        strcpy(author, other.author);

        generateID();
        CURRENT_BOOK_INSTANCES++;
    }

    //default constructor
    Book() : Book("Placeholder", "Placeholder", 0) {}

    ~Book()
    {
        delete[] name;
        delete[] author;
        CURRENT_BOOK_INSTANCES--;
    }

    //setters
    void setName(const char* n)
    {
        safeSet(name, n);
    }

    void setAuthor(const char* a)
    {
        safeSet(author, a);
    }

    void setLocation(int s, int p)
    {
        shelf_index = s;
        position_on_shelf = p;
    }

    const char* getName() const
    {
        return name;
    }

    const char* getAuthor() const
    {
        return author;
    }

    unsigned int getPages() const
    {
        return pages;
    }

    const char* getID() const
    {
        return id;
    }

    friend std::istream& operator>>(std::istream& is, Book& b)
    {
        char tempN[256], tempA[256];
        int tempP;

        if(is >> tempN >> tempA >> tempP)
        {
            b.setName(tempN);
            b.setAuthor(tempA);
            b.pages = tempP;
        }
        return is;
    }

    void print(std::ostream& os) const
    {
        os << "ID: " << id << ", Name: " << name << ", by " << author << author << std::endl;
        os << "Pages: " << pages << std::endl;

        if(shelf_index != -1)
        {
            os << "Shelf: " << shelf_index << ", Position: " << position_on_shelf << std::endl;
        }
    }
};

struct Shelf
{
    Book** books;
    int count;
    int currentPages;

    Shelf() : books(new Book*[500]), count(0), currentPages(0) {}
    ~Shelf() 
    {
        delete[] books;
    }
};

class Bookshelf
{
private:
    Shelf* shelves;
    int numShelves;
    int maxPagesPerShelf;
public:
    //main constructor
    Bookshelf(int n, int m) : numShelves(n), maxPagesPerShelf(m)
    {
        shelves = new Shelf[n];
    }
    ~Bookshelf()
    {
        delete[] shelves;
    }

    bool addBook(Book& b)
    {
        for(int i = 0; i < numShelves; i++)
        {
            if(shelves[i].currentPages + b.getPages() <= maxPagesPerShelf)
            {
                shelves[i].books[shelves[i].count] = &b;
                b.setLocation(i, shelves[i].count);
                shelves[i].currentPages += b.getPages();
                shelves[i].count++;
                return true;
            }
        }
        return false;
    }

    void resizeShelves(int newMaxPages)
    {
        maxPagesPerShelf = newMaxPages;
        for(int i = 0; i < numShelves; i++)
        {
            while(shelves[i].currentPages > maxPagesPerShelf && shelves[i].count > 0)
            {
                int lastIdx = shelves[i].count - 1;
                Book* toRemove = shelves[i].books[lastIdx];

                shelves[i].currentPages -= toRemove->getPages();
                toRemove->setLocation(-1, -1);
                shelves[i].count--;

                std::cout << "Removed due to resize: " << toRemove->getName() << std::endl;
            }
        }
    }

    /*
    bool strcmp(const char* firstName, const char* secondName)
    {
        for(int i = 0; i < firstName.length(); i++)
        {
            if(firstName[i] != secondName[i])
            {
                return -1;
            }
        }
        return 0;
    }
    */

    void removeBook(const char* name)
    {
        for(int i = 0; i < numShelves; i++)
        {
            for(int j = 0; j < shelves[i].count; j++)
            {
                if(strcmp(shelves[i].books[j]->getName(), name) == 0)
                {
                    shelves[i].currentPages -= shelves[i].books[j]->getPages();
                    shelves[i].books[j]->setLocation(-1, -1);

                    //изместваме останалите, за да не остават празни места между тях
                    for(int k = j; k < shelves[i].count-1; k++)
                    {
                        shelves[i].books[k] = shelves[i].books[k+1];
                        shelves[i].books[k]->setLocation(i, k);
                    }
                    shelves[i].count--;
                    return;
                }
            }
        }
    }

    Book* findBook(const char* name)
    {
        for(int i = 0; i < numShelves; i++)
        {
            for(int j = 0; j < shelves[i].count; j++)
            {
                if(strcmp(shelves[i].books[j]->getName(), name) == 0)
                {
                    return shelves[i].books[j];
                }
            }
        }
        return nullptr;
    }
};

int main()
{
    Book* all_books[500] = { nullptr };
    int total_loaded = 0;

    try
    {
        int N, M;
        std::cout << "Enter shelves N and max pages N: ";
        if(!(std::cin >> N >> M))
        {
            throw "Invalid input";
        }

        Bookshelf library(N, M);

        char filename[100];
        std::cout << "Enter name of file for loading: ";
        std::cin >> filename;

        std::ifstream file(filename);
        if(!file)
        {
            throw "The file cannot be opened!";
        }

        while(!file.eof() && total_loaded < 500)
        {
            Book* temp = new Book();
            //Book* temp = new Book("Placeholder", "Placeholder", 0);

            file >> *temp;

            if(strlen(temp->getName()) > 0 && strcmp(temp->getName(), "Placeholder") != 0)
            {
                all_books[total_loaded++] = temp;
                //all_books[total_loaded] = temp;
                //total_loaded++;
            }
            else
            {
                delete temp;
            }
        }
        file.close();

        std::cout << "Loading books on shelves" << std::endl;
        for(int i = 0; i < total_loaded; i++)
        {
            if(!library.addBook(*all_books[i]))
            {
                std::cout << "Error: the book didn't: ";
                all_books[i]->print(std::cout);
                std::cout << std::endl;
            }
        }

        std::cout << "Checking for book Rana:" << std::endl;
        Book* rana = library.findBook("Rana");
        if(rana)
        {
            std::cout << "Found: ";
            rana->print(std::cout);
            library.removeBook("Rana");
            std::cout << "The book Rana is succesfully removed from the library!" << std::endl;
        }
    }
    catch(const char* msg)
    {
        std::cerr << "ERROR: " << msg << std::endl;
    }
    catch(...)
    {
        std::cerr << "Unexpected error" << std::endl;
    }

    for(int i = 0; i < total_loaded; i++)
    {
        delete all_books[i];
    }
    

    return 0;
}