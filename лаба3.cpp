#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <locale>
#include <codecvt>
#include <limits>
#include <iomanip>

void setRussianLocale() {
    std::locale::global(std::locale(""));
    std::wcout.imbue(std::locale());
}

class InvalidResidentException : public std::exception {
private:
    std::string message;

public:
    explicit InvalidResidentException(const std::string& msg) : message(msg) {}

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class ResidentNotFoundException : public std::exception {
private:
    std::string message;

public:
    explicit ResidentNotFoundException(const std::string& msg) : message(msg) {}

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class IPaymentStrategy {
public:
    virtual ~IPaymentStrategy() = default;
    virtual double calculateCost(double baseCost) const = 0;
    virtual std::string getStrategyName() const = 0;
};

class NoDiscountStrategy : public IPaymentStrategy {
public:
    double calculateCost(double baseCost) const override {
        if (baseCost < 0) {
            throw std::invalid_argument("Базовая стоимость не может быть отрицательной");
        }
        return baseCost;
    }

    std::string getStrategyName() const override {
        return "Без льгот";
    }
};

class DiscountStrategy : public IPaymentStrategy {
private:
    double discountRate; // от 0 до 1

public:
    explicit DiscountStrategy(double rate = 0.5) {
        if (rate < 0 || rate > 1) {
            throw std::invalid_argument("Ставка скидки должна быть в диапазоне [0, 1]");
        }
        discountRate = rate;
    }

    double calculateCost(double baseCost) const override {
        if (baseCost < 0) {
            throw std::invalid_argument("Базовая стоимость не может быть отрицательной");
        }
        return baseCost * (1 - discountRate);
    }

    std::string getStrategyName() const override {
        return "Со льготами (" + std::to_string(static_cast<int>(discountRate * 100)) + "% скидка)";
    }

    double getDiscountRate() const {
        return discountRate;
    }
};

class Resident {
private:
    std::string name;
    std::string address;
    double baseServiceCost;
    std::unique_ptr<IPaymentStrategy> paymentStrategy;

public:
    Resident(const std::string& name, const std::string& address,
        double baseCost, std::unique_ptr<IPaymentStrategy> strategy)
        : name(name), address(address), baseServiceCost(baseCost),
        paymentStrategy(std::move(strategy)) {

        if (name.empty()) {
            throw InvalidResidentException("Имя жильца не может быть пустым");
        }
        if (address.empty()) {
            throw InvalidResidentException("Адрес не может быть пустым");
        }
        if (baseCost <= 0) {
            throw InvalidResidentException("Базовая стоимость услуг должна быть положительной");
        }
        if (!paymentStrategy) {
            throw InvalidResidentException("Стратегия оплаты не может быть null");
        }
    }

    double calculatePayment() const {
        return paymentStrategy->calculateCost(baseServiceCost);
    }

    void setPaymentStrategy(std::unique_ptr<IPaymentStrategy> newStrategy) {
        if (!newStrategy) {
            throw std::invalid_argument("Новая стратегия не может быть null");
        }
        paymentStrategy = std::move(newStrategy);
    }

    const std::string& getName() const { return name; }
    const std::string& getAddress() const { return address; }
    double getBaseServiceCost() const { return baseServiceCost; }
    std::string getPaymentStrategyName() const { return paymentStrategy->getStrategyName(); }

    void displayInfo() const {
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Жилец: " << name
            << "\nАдрес: " << address
            << "\nБазовая стоимость услуг: " << baseServiceCost
            << "\nТип оплаты: " << paymentStrategy->getStrategyName()
            << "\nИтоговая стоимость: " << calculatePayment()
            << "\n---\n";
    }

    void displayInfoBrief() const {
        std::cout << std::fixed << std::setprecision(2);
        std::cout << name << " (" << address << ") - "
            << calculatePayment() << " руб. ["
            << paymentStrategy->getStrategyName() << "]\n";
    }

    ~Resident() = default;
};

class HousingOffice {
private:
    std::vector<std::unique_ptr<Resident>> residents;
    std::string officeName;

public:
    explicit HousingOffice(const std::string& name) : officeName(name) {
        if (name.empty()) {
            throw std::invalid_argument("Название ЖЭС не может быть пустым");
        }
    }

    void addResident(std::unique_ptr<Resident> resident) {
        if (!resident) {
            throw InvalidResidentException("Нельзя добавить null жильца");
        }

        residents.push_back(std::move(resident));
        std::cout << "Жилец добавлен успешно.\n";
    }

    bool removeResident(const std::string& name, const std::string& address) {
        auto it = std::remove_if(residents.begin(), residents.end(),
            [&](const std::unique_ptr<Resident>& resident) {
                return resident->getName() == name && resident->getAddress() == address;
            });

        if (it != residents.end()) {
            residents.erase(it, residents.end());
            return true;
        }
        return false;
    }

    void addResidentWithDiscount(const std::string& name, const std::string& address,
        double baseCost, double discountRate = 0.5) {
        try {
            auto strategy = std::make_unique<DiscountStrategy>(discountRate);
            auto resident = std::make_unique<Resident>(name, address, baseCost, std::move(strategy));
            addResident(std::move(resident));
        }
        catch (const std::exception& e) {
            std::cerr << "Ошибка при добавлении жильца со льготами: " << e.what() << std::endl;
            throw;
        }
    }

    void addResidentWithoutDiscount(const std::string& name, const std::string& address,
        double baseCost) {
        try {
            auto strategy = std::make_unique<NoDiscountStrategy>();
            auto resident = std::make_unique<Resident>(name, address, baseCost, std::move(strategy));
            addResident(std::move(resident));
        }
        catch (const std::exception& e) {
            std::cerr << "Ошибка при добавлении жильца без льгот: " << e.what() << std::endl;
            throw;
        }
    }

    double calculateTotalCost() const {
        double total = 0.0;
        for (const auto& resident : residents) {
            total += resident->calculatePayment();
        }
        return total;
    }

    void displayAllResidents() const {
        std::cout << "\n=== ЖЭС: " << officeName << " ===\n";
        std::cout << "Количество жильцов: " << residents.size() << "\n";
        std::cout << "Список жильцов:\n";

        int index = 1;
        for (const auto& resident : residents) {
            std::cout << index++ << ". ";
            resident->displayInfo();
        }

        std::cout << "Общая стоимость услуг: " << std::fixed << std::setprecision(2)
            << calculateTotalCost() << "\n\n";
    }

    void displayResidentsBrief() const {
        std::cout << "\nСписок жильцов (" << residents.size() << " человек):\n";
        int index = 1;
        for (const auto& resident : residents) {
            std::cout << index++ << ". ";
            resident->displayInfoBrief();
        }
    }

    Resident* findResident(const std::string& name, const std::string& address) const {
        auto it = std::find_if(residents.begin(), residents.end(),
            [&](const std::unique_ptr<Resident>& resident) {
                return resident->getName() == name && resident->getAddress() == address;
            });

        return (it != residents.end()) ? it->get() : nullptr;
    }

    Resident* getResidentByIndex(size_t index) const {
        if (index < residents.size()) {
            return residents[index].get();
        }
        return nullptr;
    }

    size_t getResidentCount() const {
        return residents.size();
    }

    const std::string& getOfficeName() const {
        return officeName;
    }

    void generateTestData() {
        std::cout << "Генерация тестовых данных...\n";

        // Добавляем тестовых жильцов
        addResidentWithoutDiscount("Иванов Иван Иванович",
            "ул. Ленина, д. 10, кв. 5", 2500.0);
        addResidentWithoutDiscount("Петрова Мария Сергеевна",
            "ул. Пушкина, д. 25, кв. 12", 1800.0);
        addResidentWithDiscount("Сидоров Алексей Петрович",
            "ул. Гагарина, д. 15, кв. 7", 2000.0, 0.5);
        addResidentWithDiscount("Николаева Ольга Викторовна",
            "пр. Мира, д. 30, кв. 3", 2200.0, 0.3);
        addResidentWithoutDiscount("Козлов Дмитрий Владимирович",
            "ул. Советская, д. 5, кв. 9", 1900.0);
        addResidentWithDiscount("Федорова Елена Александровна",
            "ул. Центральная, д. 18, кв. 21", 2100.0, 0.25);

        std::cout << "Тестовые данные добавлены успешно.\n";
    }

    ~HousingOffice() = default;
};

void clearInputBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void displayMenu() {
    std::cout << "\n=========== МЕНЮ ЖИЛИЩНО-ЭКСПЛУАТАЦИОННОЙ СЛУЖБЫ ===========\n";
    std::cout << "1. Показать всех жильцов\n";
    std::cout << "2. Добавить жильца\n";
    std::cout << "3. Добавить жильца со льготами\n";
    std::cout << "4. Удалить жильца\n";
    std::cout << "5. Найти жильца\n";
    std::cout << "6. Изменить тип оплаты жильца\n";
    std::cout << "7. Показать общую стоимость услуг\n";
    std::cout << "8. Загрузить тестовые данные\n";
    std::cout << "9. Выход\n";
    std::cout << "=========================================================\n";
    std::cout << "Выберите действие (1-9): ";
}

void addResidentMenu(HousingOffice& housingOffice) {
    std::cout << "\n=== Добавление жильца ===\n";

    std::string name, address;
    double baseCost;

    clearInputBuffer();

    std::cout << "Введите ФИО жильца: ";
    std::getline(std::cin, name);

    std::cout << "Введите адрес: ";
    std::getline(std::cin, address);

    std::cout << "Введите базовую стоимость услуг: ";
    while (!(std::cin >> baseCost) || baseCost <= 0) {
        std::cout << "Ошибка! Введите положительное число: ";
        clearInputBuffer();
    }

    int choice;
    std::cout << "\nВыберите тип оплаты:\n";
    std::cout << "1. Без льгот\n";
    std::cout << "2. Со льготами (50% скидка)\n";
    std::cout << "3. Со льготами (своя скидка)\n";
    std::cout << "Ваш выбор: ";
    std::cin >> choice;

    try {
        switch (choice) {
        case 1:
            housingOffice.addResidentWithoutDiscount(name, address, baseCost);
            break;
        case 2:
            housingOffice.addResidentWithDiscount(name, address, baseCost, 0.5);
            break;
        case 3: {
            double discount;
            std::cout << "Введите размер скидки (от 0 до 1, например 0.3 для 30%): ";
            while (!(std::cin >> discount) || discount < 0 || discount > 1) {
                std::cout << "Ошибка! Введите число от 0 до 1: ";
                clearInputBuffer();
            }
            housingOffice.addResidentWithDiscount(name, address, baseCost, discount);
            break;
        }
        default:
            std::cout << "Неверный выбор!\n";
            break;
        }
    }
    catch (const std::exception& e) {
        std::cout << "Ошибка: " << e.what() << std::endl;
    }
}

void removeResidentMenu(HousingOffice& housingOffice) {
    std::cout << "\n=== Удаление жильца ===\n";

    if (housingOffice.getResidentCount() == 0) {
        std::cout << "Список жильцов пуст.\n";
        return;
    }

    housingOffice.displayResidentsBrief();

    int choice;
    std::cout << "\nВыберите способ удаления:\n";
    std::cout << "1. Выбрать по номеру из списка\n";
    std::cout << "2. Ввести данные вручную\n";
    std::cout << "Ваш выбор: ";
    std::cin >> choice;

    clearInputBuffer();

    try {
        if (choice == 1) {
            int index;
            std::cout << "Введите номер жильца для удаления: ";
            std::cin >> index;

            if (index >= 1 && index <= housingOffice.getResidentCount()) {
                Resident* resident = housingOffice.getResidentByIndex(index - 1);
                if (resident) {
                    std::string name = resident->getName();
                    std::string address = resident->getAddress();

                    if (housingOffice.removeResident(name, address)) {
                        std::cout << "Жилец удален успешно.\n";
                    }
                }
            }
            else {
                std::cout << "Неверный номер!\n";
            }
        }
        else if (choice == 2) {
            std::string name, address;

            std::cout << "Введите ФИО жильца: ";
            std::getline(std::cin, name);

            std::cout << "Введите адрес: ";
            std::getline(std::cin, address);

            if (housingOffice.removeResident(name, address)) {
                std::cout << "Жилец удален успешно.\n";
            }
            else {
                std::cout << "Жилец не найден.\n";
            }
        }
        else {
            std::cout << "Неверный выбор!\n";
        }
    }
    catch (const std::exception& e) {
        std::cout << "Ошибка: " << e.what() << std::endl;
    }
}

void findResidentMenu(HousingOffice& housingOffice) {
    std::cout << "\n=== Поиск жильца ===\n";

    std::string name, address;

    clearInputBuffer();

    std::cout << "Введите ФИО жильца: ";
    std::getline(std::cin, name);

    std::cout << "Введите адрес: ";
    std::getline(std::cin, address);

    Resident* resident = housingOffice.findResident(name, address);
    if (resident) {
        std::cout << "\nЖилец найден:\n";
        resident->displayInfo();
    }
    else {
        std::cout << "Жилец не найден.\n";
    }
}

void changePaymentStrategyMenu(HousingOffice& housingOffice) {
    std::cout << "\n=== Изменение типа оплаты ===\n";

    if (housingOffice.getResidentCount() == 0) {
        std::cout << "Список жильцов пуст.\n";
        return;
    }

    housingOffice.displayResidentsBrief();

    int index;
    std::cout << "\nВведите номер жильца для изменения типа оплаты: ";
    std::cin >> index;

    if (index >= 1 && index <= housingOffice.getResidentCount()) {
        Resident* resident = housingOffice.getResidentByIndex(index - 1);
        if (resident) {
            std::cout << "\nТекущий тип оплаты: " << resident->getPaymentStrategyName() << "\n";

            std::cout << "\nВыберите новый тип оплаты:\n";
            std::cout << "1. Без льгот\n";
            std::cout << "2. Со льготами (50% скидка)\n";
            std::cout << "3. Со льготами (своя скидка)\n";
            std::cout << "4. Отмена\n";
            std::cout << "Ваш выбор: ";

            int choice;
            std::cin >> choice;

            try {
                switch (choice) {
                case 1:
                    resident->setPaymentStrategy(std::make_unique<NoDiscountStrategy>());
                    std::cout << "Тип оплаты изменен на 'Без льгот'\n";
                    break;
                case 2:
                    resident->setPaymentStrategy(std::make_unique<DiscountStrategy>(0.5));
                    std::cout << "Тип оплаты изменен на 'Со льготами (50% скидка)'\n";
                    break;
                case 3: {
                    double discount;
                    std::cout << "Введите размер скидки (от 0 до 1): ";
                    while (!(std::cin >> discount) || discount < 0 || discount > 1) {
                        std::cout << "Ошибка! Введите число от 0 до 1: ";
                        clearInputBuffer();
                    }
                    resident->setPaymentStrategy(std::make_unique<DiscountStrategy>(discount));
                    std::cout << "Тип оплаты изменен успешно\n";
                    break;
                }
                case 4:
                    std::cout << "Отмена изменения.\n";
                    break;
                default:
                    std::cout << "Неверный выбор!\n";
                    break;
                }
            }
            catch (const std::exception& e) {
                std::cout << "Ошибка: " << e.what() << std::endl;
            }
        }
    }
    else {
        std::cout << "Неверный номер!\n";
    }
}

void showTotalCostMenu(HousingOffice& housingOffice) {
    std::cout << "\n=== Общая стоимость услуг ===\n";
    std::cout << "Количество жильцов: " << housingOffice.getResidentCount() << "\n";

    if (housingOffice.getResidentCount() > 0) {
        std::cout << "Общая стоимость услуг: "
            << std::fixed << std::setprecision(2)
            << housingOffice.calculateTotalCost() << " руб.\n";

        // Показать краткий список для справки
        housingOffice.displayResidentsBrief();
    }
    else {
        std::cout << "Список жильцов пуст.\n";
    }
}

int main() {
    setRussianLocale();

    try {
        HousingOffice housingOffice("ЖЭС №1 Центрального района");

        std::cout << "\nДобро пожаловать в Жилищно-Эксплуатационную Службу!\n";
        std::cout << "Создан ЖЭС: " << housingOffice.getOfficeName() << "\n";

        int choice;
        bool running = true;

        while (running) {
            displayMenu();

            if (!(std::cin >> choice)) {
                clearInputBuffer();
                std::cout << "Ошибка ввода! Пожалуйста, введите число.\n";
                continue;
            }

            switch (choice) {
            case 1:
                housingOffice.displayAllResidents();
                break;
            case 2:
                addResidentMenu(housingOffice);
                break;
            case 3:
            {
                std::string name, address;
                double baseCost, discount;

                clearInputBuffer();

                std::cout << "\n=== Добавление жильца со льготами ===\n";
                std::cout << "Введите ФИО жильца: ";
                std::getline(std::cin, name);

                std::cout << "Введите адрес: ";
                std::getline(std::cin, address);

                std::cout << "Введите базовую стоимость услуг: ";
                while (!(std::cin >> baseCost) || baseCost <= 0) {
                    std::cout << "Ошибка! Введите положительное число: ";
                    clearInputBuffer();
                }

                std::cout << "Введите размер скидки (от 0 до 1, например 0.3 для 30%): ";
                while (!(std::cin >> discount) || discount < 0 || discount > 1) {
                    std::cout << "Ошибка! Введите число от 0 до 1: ";
                    clearInputBuffer();
                }

                try {
                    housingOffice.addResidentWithDiscount(name, address, baseCost, discount);
                }
                catch (const std::exception& e) {
                    std::cout << "Ошибка: " << e.what() << std::endl;
                }
            }
            break;
            case 4:
                removeResidentMenu(housingOffice);
                break;
            case 5:
                findResidentMenu(housingOffice);
                break;
            case 6:
                changePaymentStrategyMenu(housingOffice);
                break;
            case 7:
                showTotalCostMenu(housingOffice);
                break;
            case 8:
                housingOffice.generateTestData();
                break;
            case 9:
                running = false;
                std::cout << "\nСпасибо за использование программы! До свидания!\n";
                break;
            default:
                std::cout << "Неверный выбор! Пожалуйста, введите число от 1 до 9.\n";
                break;
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}