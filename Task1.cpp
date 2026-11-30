#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/Transaction.h>
#include <Wt/Dbo/WtSqlTraits.h>
#include <Wt/Dbo/backend/Postgres.h>
#include <Wt/WDate.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <Windows.h>

namespace dbo = Wt::Dbo;

class Book;
class Shop;
class Stock;
class Sale;

class Publisher : public Wt::Dbo::Dbo<Publisher> {
public:
    std::string name{ "" };
    dbo::collection<dbo::ptr<Book>> books{};

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, name, "name");
        dbo::hasMany(a, books, dbo::ManyToOne, "publisher");
    }
};
class Book : public Wt::Dbo::Dbo<Book> {
public:
    std::string title{ "" };
    dbo::ptr<Publisher> publisher{};
    dbo::collection<dbo::ptr<Stock>> stocks{};

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, title, "title");
        dbo::belongsTo(a, publisher, "publisher");
        dbo::hasMany(a, stocks, dbo::ManyToOne, "book");
    }
};
class Shop : public Wt::Dbo::Dbo<Shop> {
public:
    std::string name{ "" };
    dbo::collection<dbo::ptr<Stock>> stocks{};

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, name, "name");
        dbo::hasMany(a, stocks, dbo::ManyToOne, "shop");
    }
};
class Stock : public Wt::Dbo::Dbo<Stock> {
public:
    dbo::ptr<Book> book{};
    dbo::ptr<Shop> shop{};
    int count{};
    dbo::collection<dbo::ptr<Sale>> sales{};

    template<class Action>
    void persist(Action& a) {
        dbo::belongsTo(a, book, "book");
        dbo::belongsTo(a, shop, "shop");
        dbo::field(a, count, "count");
        dbo::hasMany(a, sales, dbo::ManyToOne, "stock");
    }
};
class Sale : public Wt::Dbo::Dbo<Sale> {
public:
    double price{};
    Wt::WDate date_sale{};
    dbo::ptr<Stock> stock{};
    int count{};

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, price, "price");
        dbo::field(a, date_sale, "date_sale");
        dbo::belongsTo(a, stock, "stock");
        dbo::field(a, count, "count");
    }
};

void createSchema(dbo::Session& session) {
    session.mapClass<Publisher>("publisher");
    session.mapClass<Book>("book");
    session.mapClass<Shop>("shop");
    session.mapClass<Stock>("stock");
    session.mapClass<Sale>("sale");
    
    dbo::Transaction t(session);
    session.execute("SET CLIENT_ENCODING TO 'WIN1251';");

    session.createTables();
    t.commit();
}
void populateData(dbo::Session& session) {
    dbo::Transaction t(session);

    auto pub1{ session.addNew<Publisher>() };
    pub1.modify()->name = "O'Reilly";
    auto pub2{ session.addNew<Publisher>() };
    pub2.modify()->name = "Packt";

    auto book1{ session.addNew<Book>() };
    book1.modify()->title = "C++ Primer";
    book1.modify()->publisher = pub1;
    auto book2{ session.addNew<Book>() };
    book2.modify()->title = "Effective Modern C++";
    book2.modify()->publisher = pub1;
    auto book3{ session.addNew<Book>() };
    book3.modify()->title = "Learning Python";
    book3.modify()->publisher = pub2;

    auto shop1{ session.addNew<Shop>() };
    shop1.modify()->name = "Книжный мир";
    auto shop2{ session.addNew<Shop>() };
    shop2.modify()->name = "Библио-Глобус";
    auto shop3{ session.addNew<Shop>() };
    shop3.modify()->name = "Читай-город";

    auto stock1{ session.addNew<Stock>() };
    stock1.modify()->book = book1;
    stock1.modify()->shop = shop1;
    stock1.modify()->count = 10;
    auto stock2{ session.addNew<Stock>() };
    stock2.modify()->book = book2;
    stock2.modify()->shop = shop1;
    stock2.modify()->count = 5;
    auto stock3{ session.addNew<Stock>() };
    stock3.modify()->book = book1;
    stock3.modify()->shop = shop2;
    stock3.modify()->count = 7;
    auto stock4{ session.addNew<Stock>() };
    stock4.modify()->book = book3;
    stock4.modify()->shop = shop3;
    stock4.modify()->count = 3;

    auto sale1{ session.addNew<Sale>() };
    sale1.modify()->price = 1500.0;
    sale1.modify()->date_sale = Wt::WDate(2025, 1, 10);
    sale1.modify()->stock = stock1;
    sale1.modify()->count = 2;
    auto sale2{ session.addNew<Sale>() };
    sale2.modify()->price = 1200.0;
    sale2.modify()->date_sale = Wt::WDate(2025, 1, 15);
    sale2.modify()->stock = stock3;
    sale2.modify()->count = 1;

    t.commit();
}
void queryShopsByPublisher(dbo::Session& session, const std::string& publisherIdentifier) {
    dbo::Transaction t(session);

    dbo::Query<std::string> query;
    try {
        long long pid = std::stoll(publisherIdentifier);
        query = session.query<std::string>(
            "SELECT shop.name "
            "FROM shop "
            "JOIN stock ON stock.shop_id = shop.id "
            "JOIN book  ON stock.book_id = book.id "
            "WHERE book.publisher_id = ? "
            "GROUP BY shop.name");
        query.bind(pid);
    }
    catch (const std::exception&) {
        query = session.query<std::string>(
            "SELECT shop.name "
            "FROM shop "
            "JOIN stock ON stock.shop_id = shop.id "
            "JOIN book  ON stock.book_id = book.id "
            "JOIN publisher ON book.publisher_id = publisher.id "
            "WHERE publisher.name = ? "
            "GROUP BY shop.name");
        query.bind(publisherIdentifier);
    }
    auto results = query.resultList();

    if (results.empty()) { std::cout << "Магазины, продающие книги данного издателя, не найдены." << std::endl; }
    else {
        std::cout << "Магазины, продающие книги издателя: " << std::endl;
        for (const auto& shopName : results) {
            std::cout << "  - " << shopName << std::endl;
        }
    }
    t.commit();
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    try {
        const std::string connStr{
            "host=localhost "
            "port=5432 "
            "dbname=win1251 "
            "user=postgres "
            "password=8624"
        };
        auto postgres = std::make_unique<Wt::Dbo::backend::Postgres>(connStr);
        dbo::Session session;
        session.setConnection(std::move(postgres));

        createSchema(session);
        std::cout << "Таблицы успешно созданы." << std::endl;

        populateData(session);
        std::cout << "Тестовые данные добавлены." << std::endl;

        std::string input{ "" };
        std::cout << "Введите ID или имя издателя: ";
        std::getline(std::cin, input);
        queryShopsByPublisher(session, input);
    }
    catch (const dbo::Exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }
    return EXIT_SUCCESS;
}