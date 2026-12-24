#pragma once

#include "Food.h"
#include "Appetizer.h"
#include "HotDish.h"
#include "Dessert.h"
#include "Drink.h"
#include "Salad.h"
#include "Bakery.h"
#include "SideDish.h"
#include <memory>
#include <QString>

inline std::shared_ptr<Food> create_food_by_category(int id, const QString& name,
                                                       const QString& category, double price) {
    if (category == "Закуски") return std::make_shared<Appetizer>(id, name, price);
    if (category == "Горячие блюда") return std::make_shared<HotDish>(id, name, price);
    if (category == "Десерты") return std::make_shared<Dessert>(id, name, price);
    if (category == "Напитки") return std::make_shared<Drink>(id, name, price);
    if (category == "Салаты") return std::make_shared<Salad>(id, name, price);
    if (category == "Выпечка") return std::make_shared<Bakery>(id, name, price);
    return std::make_shared<SideDish>(id, name, price);
}
