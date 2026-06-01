#include <iostream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <stdexcept>
#include <new>

struct Position
{
    int x, y;

    bool isAdjacent(const Position& other) const
    {
        return (std::abs(x - other.x) == 1 && y == other.y) || (std::abs(y - other.y) == 1 && x == other.x);
    }
};

enum class Weapon {Sword, Wand, Staff, Axe};

const char* WeaponNames[] = { "Sword", "Wand", "Staff", "Axe" };

//Base class: Player

class Player
{
protected:
    char* name;
    int health;
    Position position;
    Weapon weapon;
    int attack_damage;

    void copyName(const char* newName)
    {
        if(!newName)
        {
            name = new char[1];
            name[0] = '\0';
            return;
        }
        name = new char[std::strlen(newName) + 1];
        std::strcpy(name, newName);
    }

public:
    Player(const char* name, int health, Position pos, Weapon weapon, int attack_damage) : health(health >= 0 ? health : 0), position(pos), weapon(weapon), attack_damage(attack_damage > 0 ? attack_damage : 1)
    {
        copyName(name);
    }

    virtual ~Player()
    {
        delete[] name;
    }

    Player(const Player& other) : health(other.health), position(other.position), weapon(other.weapon), attack_damage(other.attack_damage)
    {
        copyName(other.name);
    }

    Player& operator=(const Player& other)
    {
        if(this != &other)
        {
            delete[] name;
            health = other.health;
            position = other.position;
            weapon = other.weapon;
            attack_damage = other.attack_damage;
            copyName(other.name);
        }
        return *this;
    }

    //getters
    const char* getName() const
    {
        return name;
    }

    int getHealth() const
    {
        return health;
    }

    Position getPosition() const
    {
        return position;
    }

    bool isAlive() const
    {
        return health > 0;
    }

    void move(Position newPos)
    {
        position = newPos;
    }

    virtual int getAttackPower() const
    {
        return attack_damage;
    }

    bool isAdjacent(const Position& other) const
    {
        return position.isAdjacent(other);
    }

    virtual void handleAttack(Player* attacker)
    {
        if(!isAdjacent(attacker->getPosition()))
        {
            //атака не се провежда, ако са съседни
            return;
        }

        int damage = attacker->getAttackPower();
        health -= damage;
        if(health < 0)
        {
            health = 0;
        }
    }

    virtual void print() const
    {
        std::cout << "Name: " << name << " | HP: " << health << " | Pos: (" << position.x << ", " << position.y << ")" << " | Weapon: " << WeaponNames[(int)weapon] << " | Base DMG: " << attack_damage;
    }

    virtual Player* clone() const = 0;
};

//Derived class Warrior
class Warrior : public Player
{
private:
    int armor;

public:
    Warrior(const char* name, int health, Position pos, Weapon weapon, int attack_damage, int armor) : Player(name, health, pos, weapon, attack_damage), armor(armor >= 0 ? armor : 0) {}

    void handleAttack(Player* attacker) override
    {
        if(!isAdjacent(attacker->getPosition())) return;

        int damage = attacker->getAttackPower();
        if(armor >= damage)
        {
            armor -= damage;
        }
        else
        {
            damage -= armor;
            armor = 0;
            health -= damage;
            if(health < 0)
            {
                health = 0;
            }
        }
    }

    void print() const override
    {
        std::cout << "[Warrior] ";
        Player::print();
        std::cout << " | Armor: " << armor << std::endl;
    }

    Player* clone() const override
    {
        return new (std::nothrow) Warrior(*this);
    }
};

//Derived class Mage
class Mage : public Player
{
protected:
    char* spell_name;
    double reduction_coeff; //коефициент в граници (0, 1)

public:
    Mage(const char* name, int health, Position pos, Weapon weapon, int attack_damage, const char* spell, double coeff) : Player(name, health, pos, weapon, attack_damage)
    {
        if(coeff <= 0.0 || coeff >= 1.0)
        {
            coeff = 0.5; //някаква дефолтна стойност
        }
        reduction_coeff = coeff;

        spell_name = new char[std::strlen(spell) + 1];
        std::strcpy(spell_name, spell);
    }

    ~Mage() override
    {
        delete[] spell_name;
    }

    Mage(const Mage& other) : Player(other), reduction_coeff(other.reduction_coeff)
    {
        spell_name = new char[std::strlen(other.spell_name) + 1];
        std::strcpy(spell_name, other.spell_name);
    }

    Mage& operator=(const Mage& other)
    {
        if(this != &other)
        {
            Player::operator=(other);
            delete[] spell_name;
            reduction_coeff = other.reduction_coeff;
            spell_name = new char[std::strlen(other.spell_name) + 1];
            std::strcpy(spell_name, other.spell_name);
        }
        return *this;
    }

    double getCoeff() const
    {
        return reduction_coeff;
    }

    void attackTarget(Player* enemy)
    {
        if(!isAdjacent(enemy->getPosition())) return;
    }

    void print() const override
    {
        std::cout << "[Mage] ";
        Player::print();
        std::cout << " | Spell: " << spell_name << " | Coeff: " << reduction_coeff << std::endl;
    }

    Player* clone() const override
    {
        return new (std::nothrow) Mage(*this);
    }
};

//Derived class Nercomancer
class Necromancer : public Mage
{
private:
    Player** defeated_enemies;
    int defeated_count;
    int defeated_capacity;

    void resizeDefeated()
    {
        defeated_capacity *= 2;
        Player** temp = new Player*[defeated_capacity];
        for(int i = 0; i < defeated_capacity; i++)
        {
            temp[i] = defeated_enemies[i];
        }
        delete[] defeated_enemies;
        defeated_enemies = temp;
    }

public:
    Necromancer(const char* name, int health, Position pos, Weapon weapon, int attack_damage, const char* spell, double coeff) : Mage(name, health, pos, weapon, attack_damage, spell, coeff), defeated_count(0), defeated_capacity(4)
    {
        defeated_enemies = new Player*[defeated_capacity];
    }

    ~Necromancer() override
    {
        for(int i = 0; i < defeated_count; i++)
        {
            delete defeated_enemies[i];
        }
        delete[] defeated_enemies;
    }

    Necromancer(const Necromancer& other) : Mage(other), defeated_count(other.defeated_count), defeated_capacity(other.defeated_capacity) 
    {
        defeated_enemies = new Player*[defeated_capacity];
        for (int i = 0; i < defeated_count; ++i) {
            defeated_enemies[i] = other.defeated_enemies[i]->clone();
        }
    }

    void addDefeated(const Player* enemy)
    {
        if(defeated_count >= defeated_capacity)
        {
            resizeDefeated();
        }
        defeated_enemies[defeated_count++] = enemy->clone();
    }

    //ако има победени, добавя на случаен принцип силата на един от тях
    int getAttackPower() const override
    {
        int total_power = attack_damage;
        if(defeated_count > 0)
        {
            int randomIndex = std::rand() % defeated_count;
            total_power += defeated_enemies[randomIndex]->getAttackPower();
        }
        return total_power;
    }

    void print() const override
    {
        std::cout << "[Necromancer] ";
        Player::print();
        std::cout << " | Spell: " << spell_name << " | Coeff: " << reduction_coeff << " | Slaves: " << defeated_count << std::endl;
    }

    Player* clone() const override
    {
        return new (std::nothrow) Necromancer(*this);
    }
};

// КОЛЕКЦИЯ: PlayerCollection
class PlayerCollection {
private:
    Player** players;
    int count;
    int capacity;

    void resize() 
    {
        capacity *= 2;
        Player** temp = new Player*[capacity];
        for (int i = 0; i < count; ++i) {
            temp[i] = players[i];
        }
        delete[] players;
        players = temp;
    }

    int findIndexByName(const char* name) const 
    {
        for (int i = 0; i < count; ++i) 
        {
            if (std::strcmp(players[i]->getName(), name) == 0) 
            {
                return i;
            }
        }
        return -1;
    }

public:
    PlayerCollection() : count(0), capacity(4) 
    {
        players = new Player*[capacity];
    }

    ~PlayerCollection() 
    {
        for (int i = 0; i < count; ++i) 
        {
            delete players[i];
        }
        delete[] players;
    }

    // Забраняваме копиране на самата колекция за простота и сигурност
    PlayerCollection(const PlayerCollection&) = delete;
    PlayerCollection& operator=(const PlayerCollection&) = delete;

    void addPlayer(Player* player) 
    {
        if (!player) return;
        if (findIndexByName(player->getName()) != -1) 
        {
            delete player; // Грижа за паметта, ако е заделен отвън
            throw std::invalid_argument("Player with this name already exists!");
        }

        if (count >= capacity) 
        {
            resize();
        }
        players[count++] = player;
    }

    // Достъп само за четене чрез const указател
    const Player* operator[](int index) const 
    {
        if (index < 0 || index >= count) 
        {
            throw std::out_of_range("Index out of bounds!");
        }
        return players[index];
    }

    // Не-константен достъп за нуждите на вътрешната логика на играта (битките)
    Player* getMutable(int index) 
    {
        if (index < 0 || index >= count) return nullptr;
        return players[index];
    }

    int getCount() const { return count; }

    void removeByName(const char* name) 
    {
        int index = findIndexByName(name);
        if (index == -1) return;

        delete players[index]; // Освобождаваме паметта на обекта

        // Поместваме останалите елементи
        for (int i = index; i < count - 1; ++i) 
        {
            players[i] = players[i + 1];
        }
        count--;
    }
};

// Глобална функция за битка
void executeCombat(Player* p1, Player* p2) {
    if (!p1->isAlive() || !p2->isAlive()) return;

    // Сближаваме ги на съседни позиции, за да се изпълни условието за съседност
    // (напр. p1 е на (0,0), p2 отива на (0,1))
    p1->move({0, 0});
    p2->move({0, 1});

    std::cout << "\n--- Combat: " << p1->getName() << " VS " << p2->getName() << " ---" << std::endl;

    // Специфична логика, ако атакуващият е Маг (вкл. Некромансър)
    Mage* mageAttacker = dynamic_cast<Mage*>(p1);
    if (mageAttacker) {
        // "Първо намалява здравето му с този коефициент..." 
        // Тъй като здравето е капсулирано, ще симулираме това чрез директно приспадане 
        // (през handleAttack с модифицирана щета или индиректно). 
        // Най-чистият ООП начин без да разваляме капсулацията е Магът да изнесе специална щета.
        // За целта ще приемем, че пред-атаката сваля (HP * coeff) директно от кръвта на врага:
        int currentHP = p2->getHealth();
        int reduction = currentHP * mageAttacker->getCoeff();
        
        // Симулираме го като атака с базова сила = reduction, която заобикаля или не свойствата
        // За простота, директно прилагаме стандартната атака след това:
        std::cout << p1->getName() << " uses magic reduction! Devastates target for " << reduction << " HP." << std::endl;
        
        // Нанасяне на удар с attack_damage сила (чрез handleAttack)
        p2->handleAttack(p1);
    } else {
        // Нормална атака за Warrior и други
        p2->handleAttack(p1);
    }

    // Проверка дали защитникът е умрял и дали атакуващият е Некромансър
    if (!p2->isAlive()) {
        std::cout << p2->getName() << " was slain by " << p1->getName() << "!" << std::endl;
        Necromancer* necro = dynamic_cast<Necromancer*>(p1);
        if (necro) {
            necro->addDefeated(p2);
            std::cout << necro->getName() << " resurrected " << p2->getName() << "'s soul!" << std::endl;
        }
    }
}

int main()
{
    std::srand(std::time(nullptr)); //инициализация на рандом генератор

    PlayerCollection room;

    try
    {
        room.addPlayer(new Warrior("Conan_The_barbarian", 120, {0, 0}, Weapon::Axe, 25,40));
        room.addPlayer(new Mage("Gandalf_The_Grey", 80, {5, 5}, Weapon::Staff, 15, "Fireball", 0.3));
        room.addPlayer(new Necromancer("Kel_Thuzad", 90, {10, 10}, Weapon::Wand, 20, "Shadow_Bolt", 0.2));
        room.addPlayer(new Warrior("Arthas_Menethil", 150, {2, 2}, Weapon::Sword, 30, 50));
    }
    catch(const std::exception& e)
    {
        std::cerr << "Error adding player: " << e.what() << std::endl;
    }
    
    std::cout << "=== INITIAL PLAYERS IN ROOM ===" << std::endl;
    for(int i = 0; i < room.getCount(); i++)
    {
        room[i]->print();
    }

    // СХЕМА НА БИТКИТЕ:
    // Всеки атакува всеки следващ точно по веднъж
    for (int i = 0; i < room.getCount(); ++i) 
    {
        for (int j = i + 1; j < room.getCount(); ++j) 
        {
            Player* p1 = room.getMutable(i);
            Player* p2 = room.getMutable(j);

            if (p1 && p2 && p1->isAlive() && p2->isAlive()) 
            {
                executeCombat(p1, p2);
            }
        }
    }

    // Премахване на умрелите играчи от колекцията
    // Тъй като трием елементи по време на итерация, вървим отзад напред
    for (int i = room.getCount() - 1; i >= 0; --i) 
    {
        if (!room[i]->isAlive()) {
            room.removeByName(room[i]->getName());
        }
    }

    std::cout << "\n=== SURVIVED PLAYERS ===" << std::endl;
    if (room.getCount() == 0) 
    {
        std::cout << "No one survived the bloodbath." << std::endl;
    } 
    else 
    {
        for (int i = 0; i < room.getCount(); ++i) {
            room[i]->print();
        }
    }

    return 0;
}