#include "array_sequence.h"
#include "shared_ptr.h"
#include "unique_ptr.h"

#include <iostream>
#include <utility>

int main() {
    // SharedPtr<int> value = make_shared<int>(42);
    // std::cout << "Начальное значение: " << *value << '\n';

    // {
    //     SharedPtr<int> copy = value;
    //     SharedPtr<int> moved(std::move(copy));
    //     *moved = 99;

    //     std::cout << "Источник перемещения пуст: " << (!copy ? "true" : "false") << '\n';
    //     std::cout << "Общее значение: " << *value << '\n';
    // }

    // std::cout << "Значение после выхода из блока: " << *value << '\n';

    // SharedPtr<MutableArraySequence<SharedPtr<int>>> array =
    //     make_shared<MutableArraySequence<SharedPtr<int>>>();
    // SharedPtr<Sequence<SharedPtr<int>>> sequence = array;
    // array.delete_ownership();
    // sequence->append(value);
    // sequence->append(make_shared<int>(7));
    // value.delete_ownership();

    // std::cout << "Значения остаются у Sequence:";
    // for (int index = 0; index < sequence->get_count(); index++) {
    //     std::cout << ' ' << *sequence->get(index);
    // }
    // std::cout << '\n';

    // UniquePtr<int> number = make_unique<int>(3);
    // UniquePtr<int> transferred(std::move(number));
    // std::cout << "Значение передано единственному владельцу: " << *transferred << '\n';
    // std::cout << "Источник пуст: " << (!number ? "true" : "false") << '\n';
    // SharedPtr<Sequence<int>> some_smart_ptr = make_shared<MutableArraySequence<int>>();
    return 0;
}
