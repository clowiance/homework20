#include <iostream>
#include "sqlite3.h"
#include <string>

class book {
private:
    std::string book_title;
    std::string book_author;
    int book_year;
    double book_cost;
public:
    explicit book(std::string title, std::string author, int year, double cost) {
        this->book_title = title;
        this->book_author = author;
        this->book_year = year;
        this->book_cost = cost;
    }
    std::string get_book_title() {
        return book_title;
    }
    std::string get_book_author() {
        return book_author;
    }
    int get_book_year() {
        return book_year;
    }
    double get_book_cost() {
        return book_cost;
    }
};

class user {
private:
    std::string user_login;
    std::string user_password;
public:
    explicit user(std::string login, std::string password) {
        this->user_login = login;
        this->user_password = password;
    }
    std::string get_user_login() {
        return user_login;
    }
    std::string get_user_password() {
        return user_password;
    }
};

int count_callback(void* data, int argc, char** argv, char**) {
    if (argc > 0) {
        *(int*)data = std::atoi(argv[0]);
    }

    return 0;
}

int login_check_callback(void* data, int argc, char** argv, char**) {
    if (argc > 0) {
        *(int*)data = 1;
    }

    return 0;
}

int show_books_callback(void* data, int argc, char** argv, char**) {
    if (argc == 5) {
        std::cout << argv[0] << " | "
            << argv[1] << " | "
            << argv[2] << " | "
            << argv[3] << " | "
            << argv[4] << std::endl;
    }

    return 0;
}

std::string read_string(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    std::cin >> std::ws;
    std::getline(std::cin, s);

    return s;
}

int main() {
    sqlite3* db;
    if (sqlite3_open("library.db", &db) != SQLITE_OK) {
        std::cout << "error" << std::endl;
        return 1;
    }

    std::string create_users = "CREATE TABLE IF NOT EXISTS users("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "login TEXT UNIQUE,"
        "password TEXT);";

    std::string create_books = "CREATE TABLE IF NOT EXISTS books("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT,"
        "author TEXT,"
        "year INTEGER,"
        "cost REAL);";

    char* err = nullptr;
    if (sqlite3_exec(db, create_users.c_str(), nullptr, nullptr, &err) != SQLITE_OK ||
        sqlite3_exec(db, create_books.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::cout << "error" << std::endl;
        sqlite3_close(db);
        return 1;
    }

    int user_count = 0;
    sqlite3_exec(db, "SELECT COUNT(*) FROM users;", count_callback, &user_count, nullptr);

    std::string current_login;

    if (user_count == 0) {
        std::string login = read_string("login: ");
        std::string pass = read_string("password: ");
        user new_user(login, pass);

        std::string sql = "INSERT INTO users(login, password) VALUES('"
            + new_user.get_user_login() + "','"
            + new_user.get_user_password() + "');";

        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK) {
            std::cout << "user registered" << std::endl;
            current_login = login;
        }
        else {
            std::cout << "error" << std::endl;
            sqlite3_close(db);
            return 1;
        }
    }

    else {
        std::string login = read_string("login: ");
        std::string pass = read_string("password: ");

        std::string sql = "SELECT 1 FROM users WHERE login='" + login + "' AND password='" + pass + "';";
        int found = 0;
        sqlite3_exec(db, sql.c_str(), login_check_callback, &found, nullptr);

        if (found == 0) {
            std::cout << "access denied" << std::endl;
            sqlite3_close(db);
            return 1;
        }

        current_login = login;
    }

    std::cout << "welcome " << current_login << "!" << std::endl;

    int choice;
    while (true) {
        std::cout << std::endl;
        std::cout << "1. add" << std::endl;
        std::cout << "2. all books" << std::endl;
        std::cout << "3. search" << std::endl;
        std::cout << "4. update" << std::endl;
        std::cout << "5. delete" << std::endl;
        std::cout << "6. exit" << std::endl;
        std::cout << "> ";
        std::cin >> choice;

        if (choice == 6) {
            break;
        }

        if (choice == 1) {
            std::string title = read_string("title: ");
            std::string author = read_string("author: ");
            int year;
            double cost;

            std::cout << "year: ";
            std::cin >> year;
            std::cout << "price: ";
            std::cin >> cost;

            book new_book(title, author, year, cost);

            std::string sql = "INSERT INTO books(title, author, year, cost) VALUES('"
                + new_book.get_book_title() + "','"
                + new_book.get_book_author() + "',"
                + std::to_string(new_book.get_book_year()) + ","
                + std::to_string(new_book.get_book_cost()) + ");";

            if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK) {
                std::cout << "added" << std::endl;
            }
            else {
                std::cout << "error" << std::endl;
            }
        }
        else if (choice == 2) {
            std::cout << "id | title | author | year | price" << std::endl;
            std::cout << "----------------------------------------" << std::endl;
            sqlite3_exec(db, "SELECT id, title, author, year, cost FROM books;", show_books_callback, nullptr, nullptr);
        }
        else if (choice == 3) {
            std::string query = read_string("search (part of title): ");
            std::cout << "id | title | author | year | price" << std::endl;
            std::cout << "----------------------------------------" << std::endl;
            std::string sql = "SELECT id, title, author, year, cost FROM books WHERE title LIKE '%" + query + "%';";
            sqlite3_exec(db, sql.c_str(), show_books_callback, nullptr, nullptr);
        }
        else if (choice == 4) {
            int id;
            std::cout << "book id: "; std::cin >> id;

            std::string title = read_string("new title: ");
            std::string author = read_string("new author: ");
            int year;
            double cost;

            std::cout << "new year: "; std::cin >> year;
            std::cout << "new price: "; std::cin >> cost;

            std::string sql = "UPDATE books SET title='" + title +
                "', author='" + author +
                "', year=" + std::to_string(year) +
                ", cost=" + std::to_string(cost) +
                " WHERE id=" + std::to_string(id) + ";";

            if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK) {
                std::cout << "updated" << std::endl;
            }
            else {
                std::cout << "error" << std::endl;
            }
        }
        else if (choice == 5) {
            int id;
            std::cout << "book id: "; std::cin >> id;
            std::string sql = "DELETE FROM books WHERE id=" + std::to_string(id) + ";";
            if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK) {
                std::cout << "deleted" << std::endl;
            }
            else {
                std::cout << "error" << std::endl;
            }
        }
        else {
            std::cout << "invalid" << std::endl;
        }
    }

    sqlite3_close(db);
    std::cout << "successful exit" << std::endl;
}
