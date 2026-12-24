#include "Food.h"
#include "DishException.h"
#include "ValidationException.h"

Food::Food(int id, const QString& name, double price)
    : id_(id), name_(name), price_(price) {
    if (name_.trimmed().isEmpty()) throw DishException("Название блюда не может быть пустым.");
    if (price < 0) throw ValidationException("Цена блюда не может быть отрицательной");
}
int Food::id() const { return id_; }
QString Food::name() const { return name_; }
double Food::price() const { return price_; }
