#include "Service.h"
#include "ServiceException.h"

Service::Service(int id, const QString& name, const QString& description,
                 double price, const QStringList& assigned_employees)
    : id_(id), name_(name.trimmed()), description_(description.trimmed()), price_(price),
      assigned_employees_(assigned_employees) {
    if (name_.isEmpty()) throw ServiceException("Название услуги не может быть пустым.");
    if (description_.isEmpty()) throw ServiceException("Описание услуги не может быть пустым.");
    if (price_ < 0.0) throw ServiceException("Стоимость услуги не может быть отрицательной.");
}

int Service::id() const { return id_; }
QString Service::name() const { return name_; }
QString Service::description() const { return description_; }
double Service::price() const { return price_; }
QStringList Service::assigned_employees() const { return assigned_employees_; }
void Service::set_name(const QString& name) { name_ = name; }
void Service::set_description(const QString& description) { description_ = description; }
void Service::set_price(double price) { price_ = price; }
void Service::set_assigned_employees(const QStringList& employees) { assigned_employees_ = employees; }
