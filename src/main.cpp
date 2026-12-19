#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Task {
    int id{};
    bool done{};
    std::string title;
    std::string due;
};

class TaskManager {
public:
    explicit TaskManager(std::string file) : file_(std::move(file)) { load(); }

    void run() {
        std::cout << "\n=== TASKS — консольный менеджер задач ===\n"
                  << "Введите help, чтобы увидеть команды.\n";
        std::string line;
        while (true) {
            std::cout << "\ntasks> " << std::flush;
            if (!std::getline(std::cin, line)) break;
            if (!handle(line)) break;
        }
    }

private:
    std::string file_;
    std::vector<Task> tasks_;
    int next_id_ = 1;

    static std::string trim(std::string s) {
        const auto first = s.find_first_not_of(" \t");
        if (first == std::string::npos) return {};
        const auto last = s.find_last_not_of(" \t");
        return s.substr(first, last - first + 1);
    }

    void load() {
        std::ifstream in(file_);
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream row(line);
            Task task;
            std::string done;
            if (std::getline(row, line, '\t')) task.id = std::stoi(line); else continue;
            if (std::getline(row, done, '\t')) task.done = done == "1"; else continue;
            std::getline(row, task.due, '\t');
            std::getline(row, task.title);
            if (!task.title.empty()) tasks_.push_back(task);
            next_id_ = std::max(next_id_, task.id + 1);
        }
    }

    void save() const {
        std::ofstream out(file_, std::ios::trunc);
        for (const auto& task : tasks_)
            out << task.id << '\t' << (task.done ? 1 : 0) << '\t'
                << task.due << '\t' << task.title << '\n';
    }

    void list(const std::vector<Task>& source) const {
        if (source.empty()) { std::cout << "Задач пока нет.\n"; return; }
        std::cout << "\n" << std::left << std::setw(5) << "ID" << std::setw(5) << "Статус"
                  << std::setw(14) << "Срок" << "Название\n" << std::string(58, '-') << '\n';
        for (const auto& task : source)
            std::cout << std::left << std::setw(5) << task.id
                      << std::setw(5) << (task.done ? "[x]" : "[ ]")
                      << std::setw(14) << (task.due.empty() ? "—" : task.due)
                      << task.title << '\n';
    }

    bool handle(const std::string& raw) {
        std::istringstream in(raw);
        std::string command; in >> command;
        if (command.empty()) return true;
        if (command == "quit" || command == "exit") return false;
        if (command == "help") {
            std::cout << "Команды:\n  add <название> | <срок YYYY-MM-DD>\n"
                      << "  list [all|todo|done]\n  done <id>\n  delete <id>\n"
                      << "  search <текст>\n  quit\n";
        } else if (command == "list") {
            std::string filter; in >> filter;
            std::vector<Task> shown;
            for (const auto& t : tasks_)
                if (filter.empty() || filter == "all" || (filter == "todo" && !t.done) || (filter == "done" && t.done)) shown.push_back(t);
            list(shown);
        } else if (command == "add") {
            std::string rest; std::getline(in, rest); rest = trim(rest);
            const auto bar = rest.find('|');
            Task task{next_id_++, false, trim(bar == std::string::npos ? rest : rest.substr(0, bar)),
                      bar == std::string::npos ? "" : trim(rest.substr(bar + 1))};
            if (task.title.empty()) { std::cout << "Название не может быть пустым.\n"; return true; }
            tasks_.push_back(task); save(); std::cout << "Добавлено: #" << task.id << "\n";
        } else if (command == "done" || command == "delete") {
            int id; if (!(in >> id)) { std::cout << "Укажите числовой ID.\n"; return true; }
            auto it = std::find_if(tasks_.begin(), tasks_.end(), [id](const Task& t) { return t.id == id; });
            if (it == tasks_.end()) { std::cout << "Задача не найдена.\n"; return true; }
            if (command == "done") { it->done = true; std::cout << "Задача выполнена.\n"; }
            else { tasks_.erase(it); std::cout << "Задача удалена.\n"; }
            save();
        } else if (command == "search") {
            std::string query; std::getline(in, query); query = trim(query);
            std::vector<Task> shown;
            for (const auto& t : tasks_) if (t.title.find(query) != std::string::npos) shown.push_back(t);
            list(shown);
        } else std::cout << "Неизвестная команда. Введите help.\n";
        return true;
    }
};

int main() { TaskManager manager("tasks.db"); manager.run(); }
