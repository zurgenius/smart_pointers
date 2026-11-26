#include "array_sequence.h"
#include "smrt_ptr.h"
#include "unique_ptr.h"

#include <iostream>
#include <utility>

int main() {
    SmrtPtr<int> value(new int(42));
    std::cout << "Начальный счётчик: " << value.use_count() << '\n';

    {
        SmrtPtr<int> copy = value;
        SmrtPtr<int> moved(std::move(copy));
        *moved = 99;

        std::cout << "После копирования и перемещения: " << value.use_count() << '\n';
        std::cout << "Источник перемещения пуст: " << std::boolalpha << !copy << '\n';
        std::cout << "Общее значение: " << *value << '\n';
    }

    std::cout << "После выхода из блока: " << value.use_count() << '\n';

    SmrtPtr<MutableArraySequence<SmrtPtr<int>>> array(new MutableArraySequence<SmrtPtr<int>>());
    SmrtPtr<Sequence<SmrtPtr<int>>> sequence = array;
    array.reset();
    sequence->append(value);
    sequence->append(SmrtPtr<int>(new int(7)));
    value.reset();

    std::cout << "Значения остаются у Sequence:";
    for (int index = 0; index < sequence->get_count(); index++) {
        std::cout << ' ' << *sequence->get(index);
    }
    std::cout << '\n';

    UniquePtr<int> number(new int(3));
    UniquePtr<int> transferred(std::move(number));
    std::cout << "Значение передано единственному владельцу: " << *transferred << '\n';
    std::cout << "Источник пуст: " << !number << '\n';

    return 0;
}
