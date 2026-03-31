// Implementation of a RefCell-like runtime borrow checker in C++
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

class RefCellError : public std::runtime_error {
public:
    explicit RefCellError(const std::string& message) : std::runtime_error(message) {}
    virtual ~RefCellError() = default;
};

class BorrowError : public RefCellError {
public:
    explicit BorrowError(const std::string& message) : RefCellError(message) {}
};

class BorrowMutError : public RefCellError {
public:
    explicit BorrowMutError(const std::string& message) : RefCellError(message) {}
};

class DestructionError : public RefCellError {
public:
    explicit DestructionError(const std::string& message) : RefCellError(message) {}
};

template <typename T>
class RefCell {
private:
    T value;
    mutable int imm_borrow_count{0};
    mutable bool mut_borrowed{false};

public:
    class Ref;
    class RefMut;

    explicit RefCell(const T& initial_value) : value(initial_value) {}
    explicit RefCell(T&& initial_value) : value(std::move(initial_value)) {}

    RefCell(const RefCell&) = delete;
    RefCell& operator=(const RefCell&) = delete;
    RefCell(RefCell&&) = delete;
    RefCell& operator=(RefCell&&) = delete;

    Ref borrow() const {
        if (mut_borrowed) {
            throw BorrowError("immutable borrow while mutable borrow active");
        }
        ++imm_borrow_count;
        return Ref(this);
    }

    std::optional<Ref> try_borrow() const {
        if (mut_borrowed) {
            return std::nullopt;
        }
        ++imm_borrow_count;
        return Ref(this);
    }

    RefMut borrow_mut() {
        if (mut_borrowed || imm_borrow_count > 0) {
            throw BorrowMutError("mutable borrow while any borrow active");
        }
        mut_borrowed = true;
        return RefMut(this);
    }

    std::optional<RefMut> try_borrow_mut() {
        if (mut_borrowed || imm_borrow_count > 0) {
            return std::nullopt;
        }
        mut_borrowed = true;
        return RefMut(this);
    }

    class Ref {
    private:
        const RefCell<T>* cell{nullptr};

        explicit Ref(const RefCell<T>* c) : cell(c) {}
        friend class RefCell<T>;

    public:
        Ref() = default;

        ~Ref() {
            if (cell) {
                --(cell->imm_borrow_count);
            }
        }

        const T& operator*() const { return cell->value; }
        const T* operator->() const { return &(cell->value); }

        Ref(const Ref& other) : cell(other.cell) {
            if (cell) {
                ++(cell->imm_borrow_count);
            }
        }

        Ref& operator=(const Ref& other) {
            if (this == &other) return *this;
            if (cell) {
                --(cell->imm_borrow_count);
            }
            cell = other.cell;
            if (cell) {
                ++(cell->imm_borrow_count);
            }
            return *this;
        }

        Ref(Ref&& other) noexcept : cell(other.cell) { other.cell = nullptr; }

        Ref& operator=(Ref&& other) noexcept {
            if (this == &other) return *this;
            if (cell) {
                --(cell->imm_borrow_count);
            }
            cell = other.cell;
            other.cell = nullptr;
            return *this;
        }
    };

    class RefMut {
    private:
        RefCell<T>* cell{nullptr};

        explicit RefMut(RefCell<T>* c) : cell(c) {}
        friend class RefCell<T>;

    public:
        RefMut() = default;

        ~RefMut() {
            if (cell) {
                cell->mut_borrowed = false;
            }
        }

        T& operator*() { return cell->value; }
        T* operator->() { return &(cell->value); }

        RefMut(const RefMut&) = delete;
        RefMut& operator=(const RefMut&) = delete;

        RefMut(RefMut&& other) noexcept : cell(other.cell) { other.cell = nullptr; }

        RefMut& operator=(RefMut&& other) noexcept {
            if (this == &other) return *this;
            if (cell) {
                cell->mut_borrowed = false;
            }
            cell = other.cell;
            other.cell = nullptr;
            return *this;
        }
    };

    ~RefCell() {
        if (imm_borrow_count > 0 || mut_borrowed) {
            throw DestructionError("RefCell destroyed while borrowed");
        }
    }
};

int main() {
    // No I/O per problem statement; logic verified by OJ tests
    return 0;
}

