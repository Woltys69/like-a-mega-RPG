#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <random>
#include <algorithm>
#include <limits>
#include <array>
#include <cassert>

// ============================================================================
// 1. Конфигурация игры (все константы и балансные значения вынесены отдельно)
// ============================================================================
namespace GameConfig {
    // Базовые параметры игрока
    constexpr int PLAYER_START_HP      = 100;
    constexpr int PLAYER_START_ATK     = 12;
    constexpr int PLAYER_START_DEF     = 8;
    constexpr int PLAYER_START_POTIONS = 3;

    // Параметры повышения уровня
    constexpr int BASE_EXP_TO_LEVEL = 80;          // умножается на уровень
    constexpr int LEVEL_UP_HP_GAIN  = 10;
    constexpr int LEVEL_UP_ATK_GAIN = 3;
    constexpr int LEVEL_UP_DEF_GAIN = 2;

    // Эффекты предметов
    constexpr int POTION_HEAL_AMOUNT = 35;
    constexpr int REST_HEAL_AMOUNT   = 40;

    // Боевые формулы
    constexpr float DAMAGE_VARIATION_MIN = 0.8f;
    constexpr float DAMAGE_VARIATION_MAX = 1.2f;
    constexpr int   CRIT_CHANCE_PERCENT  = 10;
    constexpr float LEVEL_SCALE_FACTOR   = 0.25f;   // +25% характеристик за каждый уровень >1

    // Шансы событий
    constexpr int FLEE_SUCCESS_CHANCE = 33;          // 1 из 3
    constexpr int POTION_DROP_CHANCE  = 25;          // 25%
    constexpr int REST_AMBUSH_CHANCE  = 30;          // 30%

    // Бестиарий (имя, базовое HP, атака, защита, разброс HP, разброс атаки, разброс защиты)
    struct MonsterTemplate {
        std::string_view name;
        int baseHp;
        int baseAtk;
        int baseDef;
        int hpVar;
        int atkVar;
        int defVar;
    };

    const std::array<MonsterTemplate, 5> MONSTER_TEMPLATES = {{
        {"Гоблин", 25, 12, 3, 15, 6, 4},
        {"Скелет", 30, 14, 5, 15, 6, 4},
        {"Орк",    40, 18, 7, 15, 6, 4},
        {"Тролль", 55, 22, 10, 15, 6, 4},
        {"Волк",   20, 10, 2, 15, 6, 4}
    }};
}

// ============================================================================
// 2. Утилиты: современный ГПСЧ, ввод с валидацией
// ============================================================================
class RandomEngine {
public:
    static RandomEngine& instance() {
        static RandomEngine engine;
        return engine;
    }

    // Запрет копирования и перемещения (синглтон,  ну типо я дохуя умный))) )
    RandomEngine(const RandomEngine&) = delete;
    RandomEngine& operator=(const RandomEngine&) = delete;

    int getInt(int min, int max) {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(m_mt);
    }

    float getFloat(float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(m_mt);
    }

    bool chance(int percent) {
        return getInt(0, 99) < percent;
    }

private:
    RandomEngine() : m_mt(std::random_device{}()) {}
    std::mt19937 m_mt;
};

// Вспомогательная функция безопасного ввода целого числа
int getValidatedInput() {
    int value;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Неверный ввод. Пожалуйста, введите целое число: ";
    }
    return value;
}

// ============================================================================
// 3. Классы данных с соблюдением инкапсуляции, А ТО МЕНЯ ВЫЕБУТ
// ============================================================================
class Player {
public:
    explicit Player(std::string name)
        : m_name(std::move(name))
        , m_maxHealth(GameConfig::PLAYER_START_HP)
        , m_health(m_maxHealth)
        , m_attack(GameConfig::PLAYER_START_ATK)
        , m_defense(GameConfig::PLAYER_START_DEF)
        , m_level(1)
        , m_exp(0)
        , m_potions(GameConfig::PLAYER_START_POTIONS)
    {}

    // Геттеры (константные методы) Ну разгон взял нормальный)
    const std::string& getName() const { return m_name; }
    int getHealth() const { return m_health; }
    int getMaxHealth() const { return m_maxHealth; }
    int getAttack() const { return m_attack; }
    int getDefense() const { return m_defense; }
    int getLevel() const { return m_level; }
    int getExp() const { return m_exp; }
    int getExpToNextLevel() const { return GameConfig::BASE_EXP_TO_LEVEL * m_level; }
    int getPotions() const { return m_potions; }

    bool isAlive() const { return m_health > 0; }

    // Изменение состояния
    void takeDamage(int damage) {
        m_health = std::max(0, m_health - damage);
    }

    void heal(int amount) {
        m_health = std::min(m_maxHealth, m_health + amount);
    }

    void addExp(int amount) {
        m_exp += amount;
        tryLevelUp();
    }

    void usePotion() {
        if (m_potions > 0) {
            heal(GameConfig::POTION_HEAL_AMOUNT);
            --m_potions;
        }
    }

    void addPotion(int count = 1) { m_potions += count; }

    // Отображение статистики (вывод в UI – можно вынести в отдельный класс, но для компактности оставим)
    void printStats() const {
        std::cout << "\n=== " << m_name << " ==="
                  << "\nУровень: " << m_level
                  << "\nЗдоровье: " << m_health << "/" << m_maxHealth
                  << "\nАтака: " << m_attack
                  << "\nЗащита: " << m_defense
                  << "\nОпыт: " << m_exp << "/" << getExpToNextLevel()
                  << "\nЗелья: " << m_potions << "\n";
    }

private:
    void tryLevelUp() {
        while (m_exp >= getExpToNextLevel()) {
            m_exp -= getExpToNextLevel();
            ++m_level;

            m_attack   += GameConfig::LEVEL_UP_ATK_GAIN;
            m_defense  += GameConfig::LEVEL_UP_DEF_GAIN;
            m_maxHealth += GameConfig::LEVEL_UP_HP_GAIN;
            m_health    = m_maxHealth;

            std::cout << "\n=== УРОВЕНЬ ПОВЫШЕН! ==="
                      << "\nТеперь вы уровня " << m_level
                      << "\nЗдоровье +" << GameConfig::LEVEL_UP_HP_GAIN
                      << ", Атака +" << GameConfig::LEVEL_UP_ATK_GAIN
                      << ", Защита +" << GameConfig::LEVEL_UP_DEF_GAIN << "\n";
        }
    }

    std::string m_name;
    int m_maxHealth;
    int m_health;
    int m_attack;
    int m_defense;
    int m_level;
    int m_exp;
    int m_potions;
};

class Monster {
public:
    Monster(std::string name, int health, int attack, int defense)
        : m_name(std::move(name))
        , m_maxHealth(health)
        , m_health(health)
        , m_attack(attack)
        , m_defense(defense)
    {}

    const std::string& getName() const { return m_name; }
    int getHealth() const { return m_health; }
    int getAttack() const { return m_attack; }
    int getDefense() const { return m_defense; }

    bool isAlive() const { return m_health > 0; }

    void takeDamage(int damage) {
        m_health = std::max(0, m_health - damage);
    }

    void printStats() const {
        std::cout << "HP " << m_health << "/" << m_maxHealth
                  << ", Атака " << m_attack << ", Защита " << m_defense;
    }

private:
    std::string m_name;
    int m_maxHealth;
    int m_health;
    int m_attack;
    int m_defense;
};

// ============================================================================
// 4. Боевая механика и фабрика(роддом) монстров
// ============================================================================
class CombatEngine {
public:
    // Рассчёт урона атакующего по защищающемуся
    static int calculateDamage(int attackerAtk, int defenderDef, bool isPlayer) {
        int baseDamage = std::max(1, attackerAtk - defenderDef / 3);
        
        float variation = RandomEngine::instance().getFloat(
            GameConfig::DAMAGE_VARIATION_MIN,
            GameConfig::DAMAGE_VARIATION_MAX
        );
        int damage = static_cast<int>(baseDamage * variation);
        damage = std::max(1, damage);

        if (RandomEngine::instance().chance(GameConfig::CRIT_CHANCE_PERCENT)) {
            damage *= 2;
            std::cout << " КРИТИЧЕСКИЙ УДАР!  ";
        }
        return damage;
    }
};

class MonsterFactory {
public:
    static std::unique_ptr<Monster> createRandomMonster(int playerLevel) {
        const auto& tmpl = GameConfig::MONSTER_TEMPLATES[
            RandomEngine::instance().getInt(0, static_cast<int>(GameConfig::MONSTER_TEMPLATES.size()) - 1)
        ];

        float levelScale = 1.0f + (playerLevel - 1) * GameConfig::LEVEL_SCALE_FACTOR;

        auto randStat = [&](int base, int var) -> int {
            return static_cast<int>((base + RandomEngine::instance().getInt(0, var)) * levelScale);
        };

        int hp  = randStat(tmpl.baseHp,  tmpl.hpVar);
        int atk = randStat(tmpl.baseAtk, tmpl.atkVar);
        int def = randStat(tmpl.baseDef, tmpl.defVar);

        return std::make_unique<Monster>(std::string(tmpl.name), hp, atk, def);
    }
};

// ============================================================================
// 5. Логика битвы (чистая функция, управляющая боем)
// ============================================================================
enum class BattleResult { Victory, Defeat, Flee };

BattleResult runBattle(Player& player) {
    auto enemy = MonsterFactory::createRandomMonster(player.getLevel());
    float levelScale = 1.0f + (player.getLevel() - 1) * GameConfig::LEVEL_SCALE_FACTOR;

    std::cout << "\n!!! Встречен " << enemy->getName() << " !!!\n";
    if (player.getLevel() > 1) {
        std::cout << "!!! Враг усилен вашим уровнем (множитель x" << levelScale << ")\n";
    }
    std::cout << "Его характеристики: ";
    enemy->printStats();
    std::cout << "\n";

    while (enemy->isAlive() && player.isAlive()) {
        // Ход игрока
        std::cout << "\n1. Атаковать\n2. Использовать зелье (" << player.getPotions() << " шт.)\n3. Бежать\n";
        int choice = getValidatedInput();

        switch (choice) {
            case 1: {
                int dmg = CombatEngine::calculateDamage(player.getAttack(), enemy->getDefense(), true);
                enemy->takeDamage(dmg);
                std::cout << "Вы нанесли " << dmg << " урона! ";
                if (enemy->isAlive()) std::cout << "HP врага: " << enemy->getHealth();
                std::cout << "\n";
                break;
            }
            case 2:
                if (player.getPotions() > 0) {
                    player.usePotion();
                    std::cout << "Здоровье +" << GameConfig::POTION_HEAL_AMOUNT
                              << "! Текущее HP: " << player.getHealth() << "/" << player.getMaxHealth() << "\n";
                } else {
                    std::cout << "У вас нет зелий!\n";
                }
                break;
            case 3:
                if (RandomEngine::instance().chance(GameConfig::FLEE_SUCCESS_CHANCE)) {
                    std::cout << "Вы сбежали!\n";
                    return BattleResult::Flee;
                } else {
                    std::cout << "Побег не удался!\n";
                }
                break;
            default:
                std::cout << "Неизвестное действие.\n";
                continue; // пропускаем ход монстра
        }

        // Ответный ход монстра, если он жив
        if (enemy->isAlive()) {
            int dmg = CombatEngine::calculateDamage(enemy->getAttack(), player.getDefense(), false);
            player.takeDamage(dmg);
            std::cout << enemy->getName() << " нанёс " << dmg << " урона! ";
            if (player.isAlive()) {
                std::cout << "Ваше здоровье: " << player.getHealth() << "/" << player.getMaxHealth();
            }
            std::cout << "\n";
        }
    }

    if (!player.isAlive()) {
        std::cout << "\n=== ВАШ ГЕРОЙ ПАЛ В БОЮ ===\n";
        return BattleResult::Defeat;
    }

    // Победа
    int expGain = static_cast<int>((15 + (enemy->getAttack() + enemy->getDefense()) / 2) * levelScale);
    player.addExp(expGain);
    std::cout << "\nПобеда! Получено " << expGain << " опыта.\n";

    if (RandomEngine::instance().chance(GameConfig::POTION_DROP_CHANCE)) {
        player.addPotion();
        std::cout << "Вы нашли зелье! Теперь у вас " << player.getPotions() << " шт.\n";
    }
    return BattleResult::Victory;
}

// ============================================================================
// 6. Механика отдыха
// ============================================================================
void rest(Player& player) {
    std::cout << "Вы решили отдохнуть...\n";
    if (RandomEngine::instance().chance(GameConfig::REST_AMBUSH_CHANCE)) {
        std::cout << "Внезапно на вас напали во время отдыха!\n";
        runBattle(player);
    } else {
        player.heal(GameConfig::REST_HEAL_AMOUNT);
        std::cout << "Вы спокойно отдохнули. Здоровье +" << GameConfig::REST_HEAL_AMOUNT
                  << ". Текущее HP: " << player.getHealth() << "/" << player.getMaxHealth() << "\n";
    }
}

// ============================================================================
// 7. Главный игровой цикл
// ============================================================================
int main() {
    // Настройка локали (для Windows; в Linux и так работает UTF-8, но это просто как дань уважение легаси хуете)
    std::setlocale(LC_ALL, "ru_RU.UTF-8");

    std::cout << "Введите имя героя: ";
    std::string heroName;
    std::cin >> heroName;

    Player hero(heroName);

    while (hero.isAlive()) {
        hero.printStats();
        std::cout << "\nВыберите действие:\n"
                  << "1. Исследовать подземелье\n"
                  << "2. Отдохнуть (+" << GameConfig::REST_HEAL_AMOUNT << " HP, "
                  << GameConfig::REST_AMBUSH_CHANCE << "% шанс боя)\n"
                  << "3. Выход\n";

        int choice = getValidatedInput();

        if (choice == 1) {
            runBattle(hero);
        } else if (choice == 2) {
            rest(hero);
        } else if (choice == 3) {
            break;
        } else {
            std::cout << "Пожалуйста, выберите 1, 2 или 3.\n";
        }
    }

    std::cout << "Игра завершена!\n";
    return 0;
}