#include "OrderDialog.h"
#include "ValidationException.h"
#include "EventLogger.h"
#include "ValidationUtils.h"
#include "Appetizer.h"
#include "HotDish.h"
#include "Dessert.h"
#include <QVBoxLayout>
#include <QScrollArea>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QGroupBox>
#include <QPushButton>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QListWidget>
#include <QToolButton>
#include <QMenu>
#include <QSplitter>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QFrame>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QDate>
#include <QMap>
#include <QInputDialog>
#include <algorithm>

OrderDialog::OrderDialog(CateringManager& manager, QWidget* parent, int fixed_client_id, const Order* existing_order)
    : QDialog(parent), manager_(manager), fixed_client_id_(fixed_client_id), existing_order_(existing_order) {
    setWindowTitle(existing_order ? "Изменение заказа" : "Оформление заказа");
    resize(1120, 900);
    auto* outer_layout = new QVBoxLayout(this);
    auto* scroll_area = new QScrollArea(this);
    scroll_area->setWidgetResizable(true);
    scroll_area->setFrameShape(QFrame::NoFrame);
    scroll_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll_area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll_area->viewport()->setAttribute(Qt::WA_OpaquePaintEvent, false);
    auto* content_widget = new QWidget;
    auto* main_layout = new QVBoxLayout(content_widget);
    auto* steps = new QStackedWidget(content_widget);
    auto* info_page = new QWidget;
    auto* menu_page = new QWidget;
    auto* services_page = new QWidget;
    auto* info_layout = new QVBoxLayout(info_page);
    auto* menu_layout = new QVBoxLayout(menu_page);
    auto* services_layout = new QVBoxLayout(services_page);
    steps->addWidget(info_page);
    steps->addWidget(menu_page);
    steps->addWidget(services_page);
    auto* info_heading = new QLabel("ЭТАП 1 ИЗ 3 — ИНФОРМАЦИЯ О МЕРОПРИЯТИИ");
    info_heading->setStyleSheet("font-size:16px;font-weight:700;color:#176b55;padding:8px;");
    info_layout->addWidget(info_heading);
    auto* menu_heading = new QLabel("ЭТАП 2 ИЗ 3 — ВЫБОР БЛЮД");
    menu_heading->setStyleSheet("font-size:16px;font-weight:700;color:#176b55;padding:8px;");
    menu_layout->addWidget(menu_heading);
    auto* services_heading = new QLabel("ЭТАП 3 ИЗ 3 — ДОПОЛНИТЕЛЬНЫЕ УСЛУГИ И ПЕРСОНАЛ");
    services_heading->setStyleSheet("font-size:16px;font-weight:700;color:#176b55;padding:8px;");
    services_layout->addWidget(services_heading);
    auto* form = new QFormLayout;
    client_combo_ = new QComboBox; client_combo_->setMinimumWidth(260);
    for (const auto& client : manager_.clients()) client_combo_->addItem(client.full_name(), client.id());
    if (fixed_client_id_ > 0) {
        int idx = client_combo_->findData(fixed_client_id_);
        if (idx >= 0) client_combo_->setCurrentIndex(idx);
        client_combo_->setEnabled(false);
    }
    event_combo_ = new QComboBox; event_combo_->setMinimumWidth(260);
    event_combo_->addItems({"Банкет", "Свадьба", "Корпоратив", "Фуршет", "Деловое мероприятие", "День рождения", "Другое"});
    date_edit_ = new QLineEdit;
    date_edit_->setPlaceholderText("ДД.ММ.ГГГГ");
    date_edit_->setAlignment(Qt::AlignCenter);
    date_edit_->setMaxLength(10);
    date_edit_->setInputMethodHints(Qt::ImhDigitsOnly);
    date_edit_->setValidator(new QRegularExpressionValidator(QRegularExpression(R"(^[0-9.]{0,10}$)"), date_edit_));
    date_edit_->setText(QDate::currentDate().addDays(7).toString("dd.MM.yyyy"));
    connect(date_edit_, &QLineEdit::textEdited, this, [this](const QString& input) {
        QString digits;
        for (const QChar ch : input) if (ch.isDigit()) digits += ch;
        if (digits.size() > 8) digits = digits.left(8);
        QString formatted;
        if (digits.size() > 4) formatted = digits.left(2) + "." + digits.mid(2, 2) + "." + digits.mid(4);
        else if (digits.size() > 2) formatted = digits.left(2) + "." + digits.mid(2);
        else formatted = digits;
        if (formatted != input) {
            const int cursor = formatted.size();
            date_edit_->setText(formatted);
            date_edit_->setCursorPosition(cursor);
        }
    });
    street_edit_ = new QLineEdit; street_edit_->setAlignment(Qt::AlignCenter); street_edit_->setPlaceholderText("Сначала введите улицу");
    house_edit_ = new QLineEdit; house_edit_->setAlignment(Qt::AlignCenter); house_edit_->setPlaceholderText("Затем номер дома"); house_edit_->setMaximumWidth(150);
    auto* address_row = new QWidget; auto* address_layout = new QHBoxLayout(address_row); address_layout->setContentsMargins(0,0,0,0); address_layout->addWidget(street_edit_,1); address_layout->addWidget(house_edit_);
    guest_spin_ = new QSpinBox; guest_spin_->setRange(1, 10000); guest_spin_->setValue(30);
    guest_spin_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    guest_spin_->setMinimumWidth(110);
    guest_spin_->setAlignment(Qt::AlignCenter); guest_spin_->setStyleSheet("QSpinBox { padding: 5px 8px; min-height: 28px; font-size: 14px; }");
    form->addRow("Клиент:", client_combo_); form->addRow("Тип мероприятия:", event_combo_);
    form->addRow("Дата:", date_edit_); form->addRow("Адрес:", address_row); form->addRow("Количество гостей:", guest_spin_);
    info_layout->addLayout(form);
    menu_layout->addWidget(new QLabel("Поиск блюд:"));
    search_edit_ = new QLineEdit; search_edit_->setPlaceholderText("Введите название блюда или категорию..."); menu_layout->addWidget(search_edit_);
    menu_layout->addWidget(new QLabel("Меню — сначала добавьте блюдо, затем укажите его количество:"));
    auto* smart_menu_button = new QPushButton("Умный подбор меню");
    smart_menu_button->setToolTip("Подберёт базовый сбалансированный набор блюд с учётом количества гостей.");
    menu_layout->addWidget(smart_menu_button);
    dish_table_ = new QTableWidget; dish_table_->setColumnCount(5);
    dish_table_->setHorizontalHeaderLabels({"Блюдо", "Категория", "Цена, BYN", "Добавить в заказ", "Количество"});
    dish_table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    dish_table_->setMinimumHeight(260);
    dish_table_->setAlternatingRowColors(false);
    dish_table_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    dish_table_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    dish_table_->verticalHeader()->setDefaultSectionSize(38);
    dish_table_->setStyleSheet("QTableWidget { background: white; gridline-color: #e6ece9; }");
    dish_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    dish_table_->setRowCount(manager_.foods().size());
    for (int i=0;i<manager_.foods().size();++i) {
        const auto& food=manager_.foods()[i];
        dish_table_->setItem(i,0,new QTableWidgetItem(food->name()));
        dish_table_->setItem(i,1,new QTableWidgetItem(food->category()));
        dish_table_->setItem(i,2,new QTableWidgetItem(QString::number(food->price(),'f',2)));
        auto* selected=new QCheckBox;
        selected->setProperty("item_name",food->name());
        auto* qty=new QSpinBox; qty->setRange(1,100000); qty->setValue(guest_spin_->value());
        qty->setButtonSymbols(QAbstractSpinBox::NoButtons);
        qty->setMinimumWidth(125); qty->setAlignment(Qt::AlignCenter); qty->setStyleSheet("QSpinBox { padding: 5px 8px; min-height: 28px; font-size: 14px; }");
        qty->setEnabled(false);
        qty->setProperty("unit_price",food->price()); qty->setProperty("item_name",food->name()); qty->setProperty("category",food->category());
        dish_table_->setCellWidget(i,3,selected);
        dish_table_->setCellWidget(i,4,qty);
        connect(selected,&QCheckBox::toggled,this,[this,qty](bool checked){
            const bool enabled=checked;
            qty->setEnabled(enabled);
            if(enabled && qty->value()<1) qty->setValue(guest_spin_->value());
            update_total();
        });
        connect(qty,qOverload<int>(&QSpinBox::valueChanged),this,&OrderDialog::update_total);
    }
    connect(smart_menu_button, &QPushButton::clicked, this, [this]() {
        bool budget_ok = false;
        const double budget = QInputDialog::getDouble(this, "Параметры умного меню",
            "Бюджет на одного гостя только на блюда (BYN):", 35.0, 5.0, 1000.0, 2, &budget_ok);
        if (!budget_ok) return;

        const int guests = guest_spin_->value();
        const QString event = event_combo_->currentText();

        // Профиль мероприятия задаёт число РАЗНЫХ блюд в каждой категории.
        // Количество порций одной позиции рассчитывается отдельно и не меняется от типа мероприятия.
        QStringList category_order;
        QMap<QString, int> target_varieties;
        const auto set_profile = [&](const QStringList& order, const QMap<QString, int>& targets) {
            category_order = order;
            target_varieties = targets;
        };

        if (event == "Фуршет") {
            set_profile({"Закуски", "Выпечка", "Напитки", "Салаты", "Десерты", "Горячие блюда", "Гарниры"},
                {{"Закуски", 6}, {"Выпечка", 3}, {"Напитки", 2}, {"Салаты", 2},
                 {"Десерты", 2}, {"Горячие блюда", 1}, {"Гарниры", 1}});
        } else if (event == "Корпоратив") {
            set_profile({"Горячие блюда", "Гарниры", "Салаты", "Закуски", "Напитки", "Десерты", "Выпечка"},
                {{"Горячие блюда", 4}, {"Гарниры", 3}, {"Салаты", 3}, {"Закуски", 2},
                 {"Напитки", 2}, {"Десерты", 1}, {"Выпечка", 1}});
        } else if (event == "Свадьба") {
            set_profile({"Горячие блюда", "Закуски", "Салаты", "Десерты", "Напитки", "Гарниры", "Выпечка"},
                {{"Горячие блюда", 3}, {"Закуски", 4}, {"Салаты", 3}, {"Десерты", 3},
                 {"Напитки", 3}, {"Гарниры", 2}, {"Выпечка", 2}});
        } else if (event == "Банкет") {
            set_profile({"Горячие блюда", "Салаты", "Закуски", "Гарниры", "Напитки", "Десерты", "Выпечка"},
                {{"Горячие блюда", 4}, {"Салаты", 3}, {"Закуски", 3}, {"Гарниры", 3},
                 {"Напитки", 2}, {"Десерты", 2}, {"Выпечка", 1}});
        } else if (event == "День рождения") {
            set_profile({"Закуски", "Десерты", "Напитки", "Горячие блюда", "Салаты", "Выпечка", "Гарниры"},
                {{"Закуски", 4}, {"Десерты", 3}, {"Напитки", 3}, {"Горячие блюда", 2},
                 {"Салаты", 2}, {"Выпечка", 2}, {"Гарниры", 1}});
        } else if (event == "Деловое мероприятие") {
            set_profile({"Выпечка", "Напитки", "Салаты", "Закуски", "Горячие блюда", "Десерты", "Гарниры"},
                {{"Выпечка", 3}, {"Напитки", 3}, {"Салаты", 3}, {"Закуски", 2},
                 {"Горячие блюда", 2}, {"Десерты", 1}, {"Гарниры", 1}});
        } else {
            set_profile({"Закуски", "Горячие блюда", "Салаты", "Напитки", "Десерты", "Гарниры", "Выпечка"},
                {{"Закуски", 3}, {"Горячие блюда", 2}, {"Салаты", 2}, {"Напитки", 2},
                 {"Десерты", 2}, {"Гарниры", 2}, {"Выпечка", 1}});
        }

        // Бюджет увеличивает число разновидностей, но не размер порции отдельного блюда.
        double variety_factor = 1.0;
        QString budget_level;
        if (budget < 20.0) { variety_factor = 0.65; budget_level = "Эконом"; }
        else if (budget < 35.0) { variety_factor = 0.85; budget_level = "Базовый"; }
        else if (budget < 55.0) { variety_factor = 1.0; budget_level = "Стандарт"; }
        else if (budget < 90.0) { variety_factor = 1.35; budget_level = "Расширенный"; }
        else { variety_factor = 1.7; budget_level = "Премиум"; }

        for (auto it = target_varieties.begin(); it != target_varieties.end(); ++it)
            it.value() = qMax(1, qRound(it.value() * variety_factor));

        // Норма порций на гостя для ОДНОЙ выбранной разновидности.
        // Она одинакова для всех мероприятий: мероприятие меняет разнообразие, а не количество одной позиции.
        const QMap<QString, double> portions_per_guest = {
            {"Закуски", 0.20}, {"Выпечка", 0.15}, {"Напитки", 0.60},
            {"Салаты", 0.25}, {"Горячие блюда", 0.25}, {"Десерты", 0.25}, {"Гарниры", 0.25}
        };

        for (int i = 0; i < dish_table_->rowCount(); ++i) {
            auto* check = qobject_cast<QCheckBox*>(dish_table_->cellWidget(i, 3));
            auto* quantity = qobject_cast<QSpinBox*>(dish_table_->cellWidget(i, 4));
            if (check) check->setChecked(false);
            if (quantity) quantity->setValue(guests);
        }

        struct Candidate { int row; int portions; double cost_per_guest; QString name; };
        QMap<QString, QVector<Candidate>> candidates_by_category;
        QMap<QString, int> selected_by_category;
        int chosen = 0;
        double estimated_per_guest = 0.0;

        for (const QString& category : category_order) {
            const int portions = qMax(1, qRound(guests * portions_per_guest.value(category, 0.5)));
            auto& candidates = candidates_by_category[category];
            for (int row = 0; row < dish_table_->rowCount(); ++row) {
                if (!dish_table_->item(row, 1) || !dish_table_->item(row, 2) || !dish_table_->item(row, 0)) continue;
                if (dish_table_->item(row, 1)->text().compare(category, Qt::CaseInsensitive) != 0) continue;
                bool price_ok = false;
                const double price = dish_table_->item(row, 2)->text().toDouble(&price_ok);
                if (!price_ok || price <= 0.0) continue;
                const double cost = price * portions / guests;
                candidates.append({row, portions, cost, dish_table_->item(row, 0)->text()});
            }
            std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
                if (qAbs(a.cost_per_guest - b.cost_per_guest) > 0.000001)
                    return a.cost_per_guest < b.cost_per_guest;
                return a.name.localeAwareCompare(b.name) < 0;
            });
            selected_by_category[category] = 0;
        }

        // Сначала берём по одной позиции из приоритетных категорий мероприятия,
        // затем добавляем следующие разновидности по кругу. Так меню остаётся разнообразным.
        QMap<QString, int> candidate_index;
        bool made_progress = true;
        while (made_progress) {
            made_progress = false;
            for (const QString& category : category_order) {
                if (selected_by_category.value(category) >= target_varieties.value(category, 1)) continue;
                const auto& candidates = candidates_by_category.value(category);
                int index = candidate_index.value(category, 0);
                while (index < candidates.size()) {
                    const Candidate candidate = candidates[index++];
                    if (estimated_per_guest + candidate.cost_per_guest > budget + 0.000001) continue;
                    auto* check = qobject_cast<QCheckBox*>(dish_table_->cellWidget(candidate.row, 3));
                    auto* quantity = qobject_cast<QSpinBox*>(dish_table_->cellWidget(candidate.row, 4));
                    if (!check || !quantity) continue;
                    check->setChecked(true);
                    quantity->setValue(candidate.portions);
                    estimated_per_guest += candidate.cost_per_guest;
                    selected_by_category[category] = selected_by_category.value(category) + 1;
                    ++chosen;
                    made_progress = true;
                    break;
                }
                candidate_index[category] = index;
            }
        }

        QStringList category_summary;
        for (const QString& category : category_order) {
            const int count = selected_by_category.value(category);
            if (count > 0) category_summary << QString("%1: %2 видов").arg(category).arg(count);
        }

        QString advice;
        if (chosen == 0)
            advice = "Не удалось подобрать блюда в заданный бюджет. Увеличьте бюджет или проверьте цены в каталоге.";
        else if (chosen < 4)
            advice = "Подбор ограничен бюджетом или количеством блюд в каталоге. Можно увеличить бюджет или добавить блюда.";
        else
            advice = "Мероприятие влияет на число разных блюд в категориях. Количество порций каждой позиции рассчитано по единой норме и числу гостей.";

        QMessageBox::information(this, "Персональное меню",
            QString("Мероприятие: %1\nГостей: %2\nБюджет на гостя: %3 BYN\nУровень меню: %4\nСтоимость блюд на гостя: %5 BYN\nВыбрано разных блюд: %6\n\nРазнообразие по категориям:\n%7\n\n%8\n\nБюджет не превышен.")
                .arg(event).arg(guests).arg(budget, 0, 'f', 2).arg(budget_level)
                .arg(estimated_per_guest, 0, 'f', 2).arg(chosen)
                .arg(category_summary.join("\n")).arg(advice));
        update_total();
    });
    menu_layout->addWidget(dish_table_, 1);
    services_layout->addWidget(new QLabel("Поиск услуг:"));
    service_search_edit_ = new QLineEdit;
    service_search_edit_->setPlaceholderText("Введите название услуги...");
    services_layout->addWidget(service_search_edit_);
    services_layout->addWidget(new QLabel("Дополнительные услуги:"));
    service_table_=new QTableWidget; service_table_->setColumnCount(5); service_table_->setHorizontalHeaderLabels({"Услуга","Тариф","Стоимость","Добавить","Персонал услуги"});
    service_table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    service_table_->setMinimumHeight(180);
    service_table_->setAlternatingRowColors(false);
    service_table_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    service_table_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    service_table_->verticalHeader()->setDefaultSectionSize(38);
    service_table_->setStyleSheet("QTableWidget { background: white; gridline-color: #e6ece9; }");
    service_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    service_table_->setRowCount(manager_.services().size());
    for(int i=0;i<manager_.services().size();++i){
        const auto& service=manager_.services()[i];
        service_table_->setItem(i,0,new QTableWidgetItem(service.name()));
        service_table_->setItem(i,1,new QTableWidgetItem);
        service_table_->setItem(i,2,new QTableWidgetItem);
        auto* cb=new QCheckBox;
        cb->setProperty("base_price",service.price()); cb->setProperty("item_name",service.name());
        service_table_->setCellWidget(i,3,cb);
        auto* staff_button = new QToolButton;
        staff_button->setText("Список персонала");
        staff_button->setPopupMode(QToolButton::InstantPopup);
        auto* staff_menu = new QMenu(staff_button);
        if (service.assigned_employees().isEmpty()) {
            auto* empty_action = staff_menu->addAction("Персонал для услуги не назначен");
            empty_action->setEnabled(false);
        } else {
            for (const QString& employee : service.assigned_employees()) {
                auto* action = staff_menu->addAction(employee);
                action->setEnabled(false);
            }
        }
        staff_button->setMenu(staff_menu);
        service_table_->setCellWidget(i,4,staff_button);
        cb->setProperty("assigned_employees", service.assigned_employees());
        connect(cb,&QCheckBox::toggled,this,&OrderDialog::update_total);
    }
    services_layout->addWidget(service_table_, 1);
    main_layout->addWidget(steps, 1);
    scroll_area->setWidget(content_widget);
    outer_layout->addWidget(scroll_area, 1);
    total_label_=new QLabel; total_label_->setStyleSheet("font-size:18px;font-weight:700;color:#176b55;"); outer_layout->addWidget(total_label_);
    auto* navigation = new QHBoxLayout;
    auto* previous_button = new QPushButton("Назад");
    auto* next_button = new QPushButton("Далее");
    auto* save_button = new QPushButton("Сохранить заказ");
    auto* cancel_button = new QPushButton("Отмена");
    previous_button->setEnabled(true);
    save_button->setVisible(false);
    navigation->addWidget(previous_button);
    navigation->addStretch();
    navigation->addWidget(next_button);
    navigation->addWidget(save_button);
    navigation->addWidget(cancel_button);
    outer_layout->addLayout(navigation);
    auto update_navigation = [steps, previous_button, next_button, save_button]() {
        const int page = steps->currentIndex();
        previous_button->setEnabled(true);
        next_button->setVisible(page < 2);
        save_button->setVisible(page == 2);
    };
    connect(previous_button, &QPushButton::clicked, this, [this, steps, update_navigation]() { if (steps->currentIndex() == 0) { reject(); return; } steps->setCurrentIndex(steps->currentIndex() - 1); update_navigation(); });
    connect(next_button, &QPushButton::clicked, this, [this, steps, update_navigation]() {
        if (steps->currentIndex() == 0) {
            const QDate parsed = QDate::fromString(date_edit_->text().trimmed(), "dd.MM.yyyy");
            if (!parsed.isValid() || parsed.toString("dd.MM.yyyy") != date_edit_->text().trimmed() || parsed < QDate::currentDate()) {
                EventLogger::error("Ошибка оформления заказа: некорректная дата мероприятия");
                QMessageBox::warning(this, "Проверьте дату", "Введите корректную дату мероприятия не раньше сегодняшнего дня.");
                date_edit_->setFocus(); date_edit_->selectAll(); return;
            }
            const QString street = street_edit_->text().trimmed();
            const QString house = house_edit_->text().trimmed();
            if (!ValidationUtils::valid_street(street)) {
                EventLogger::error("Ошибка оформления заказа: некорректное название улицы");
                QMessageBox::warning(this, "Проверьте адрес", "Сначала введите корректное название улицы.");
                street_edit_->setFocus(); return;
            }
            if (!ValidationUtils::valid_house(house)) {
                EventLogger::error("Ошибка оформления заказа: некорректный номер дома");
                QMessageBox::warning(this, "Проверьте адрес", "Введите корректный номер дома, например 10, 10А или 10/2.");
                house_edit_->setFocus(); return;
            }
        }
        steps->setCurrentIndex(qMin(2, steps->currentIndex() + 1));
        update_navigation();
    });
    connect(save_button, &QPushButton::clicked, this, [this]() { try { create_order(existing_order_ ? existing_order_->id() : 1); accept(); } catch (const std::exception& e) { EventLogger::error(QString("Ошибка проверки или сохранения заказа: %1").arg(e.what())); QMessageBox::warning(this, "Проверьте заказ", e.what()); date_edit_->setFocus(); date_edit_->selectAll(); } });
    connect(cancel_button, &QPushButton::clicked, this, &OrderDialog::reject);
    connect(search_edit_,&QLineEdit::textChanged,this,[this](const QString& value){ if(!value.trimmed().isEmpty()) EventLogger::write("Поиск блюд при оформлении заказа: " + value); filter_food(value); });
    connect(service_search_edit_,&QLineEdit::textChanged,this,[this](const QString& value){ if(!value.trimmed().isEmpty()) EventLogger::write("Поиск услуг при оформлении заказа: " + value); filter_services(value); });
    connect(guest_spin_,qOverload<int>(&QSpinBox::valueChanged),this,&OrderDialog::update_total);
    if(existing_order){
        int idx=client_combo_->findData(existing_order->client_id()); if(idx>=0) client_combo_->setCurrentIndex(idx);
        event_combo_->setCurrentText(existing_order->event_type()); date_edit_->setText(existing_order->event_date().toString("dd.MM.yyyy")); { const QStringList address_parts = existing_order->address().split(", дом "); street_edit_->setText(address_parts.value(0)); house_edit_->setText(address_parts.value(1)); } guest_spin_->setValue(existing_order->guest_count());
        const auto lines=existing_order->lines();
        for(int i=0;i<dish_table_->rowCount();++i){
            auto* selected=qobject_cast<QCheckBox*>(dish_table_->cellWidget(i,3));
            auto* spin=qobject_cast<QSpinBox*>(dish_table_->cellWidget(i,4));
            for(const auto& line:lines) if(line.item_name==spin->property("item_name").toString()){
                selected->setChecked(true);
                spin->setValue(qMax(1,line.quantity));
            }
        }
        for(int i=0;i<service_table_->rowCount();++i){ auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3)); for(const auto& line:lines) if(line.item_name==cb->property("item_name").toString()) cb->setChecked(true); }
    }
    update_total();
}
void OrderDialog::filter_food(const QString& text){ for(int i=0;i<dish_table_->rowCount();++i){ QString hay=dish_table_->item(i,0)->text()+" "+dish_table_->item(i,1)->text(); dish_table_->setRowHidden(i,!hay.contains(text,Qt::CaseInsensitive)); } }
void OrderDialog::filter_services(const QString& text){ for(int i=0;i<service_table_->rowCount();++i){ QString hay=service_table_->item(i,0)->text(); service_table_->setRowHidden(i,!hay.contains(text,Qt::CaseInsensitive)); } }
static bool is_guest_based_service(const QString& name) {
    return name.contains("аренда посуды", Qt::CaseInsensitive)
        || name.contains("аренда оборудования", Qt::CaseInsensitive);
}

static double guest_based_rate(const QString& name, double base_rate, int guests) {
    if (name.contains("аренда посуды", Qt::CaseInsensitive)) {
        if (guests <= 20) return base_rate;
        if (guests <= 50) return qMax(0.0, base_rate - 0.50);
        return qMax(0.0, base_rate - 1.00);
    }
    if (name.contains("аренда оборудования", Qt::CaseInsensitive)) {
        if (guests <= 20) return base_rate;
        if (guests <= 50) return qMax(0.0, base_rate - 1.00);
        return qMax(0.0, base_rate - 2.00);
    }
    return base_rate;
}

double OrderDialog::calculate_total() const {
    double total=0;
    for(int i=0;i<dish_table_->rowCount();++i){
        auto* selected=qobject_cast<QCheckBox*>(dish_table_->cellWidget(i,3));
        auto* spin=qobject_cast<QSpinBox*>(dish_table_->cellWidget(i,4));
        if(selected->isChecked()) total+=spin->value()*spin->property("unit_price").toDouble();
    }
    for(int i=0;i<service_table_->rowCount();++i){
        auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3));
        if(cb->isChecked()){
            const QString name=cb->property("item_name").toString();
            const double base=cb->property("base_price").toDouble();
            const bool per_guest=is_guest_based_service(name);
            const double rate=per_guest?guest_based_rate(name,base,guest_spin_->value()):base;
            total+=rate*(per_guest?guest_spin_->value():1);
        }
    }
    return total;
}
QStringList OrderDialog::assigned_employees() const {
    QStringList result;
    auto add_role = [&](const QString& role) {
        for (const auto& employee : manager_.employees()) {
            if (employee.position().contains(role, Qt::CaseInsensitive)) {
                const QString entry = employee.full_name() + " — " + employee.position();
                if (!result.contains(entry)) result << entry;
            }
        }
    };

    add_role("Повар");
    add_role("Шеф-повар");
    add_role("Менеджер");

    for (int i = 0; i < service_table_->rowCount(); ++i) {
        auto* selected = qobject_cast<QCheckBox*>(service_table_->cellWidget(i, 3));
        if (!selected || !selected->isChecked()) continue;
        const QStringList employees = selected->property("assigned_employees").toStringList();
        for (const QString& employee : employees)
            if (!employee.trimmed().isEmpty() && !result.contains(employee))
                result << employee;
    }

    for (int i = 0; i < dish_table_->rowCount(); ++i) {
        auto* selected = qobject_cast<QCheckBox*>(dish_table_->cellWidget(i, 3));
        auto* spin = qobject_cast<QSpinBox*>(dish_table_->cellWidget(i, 4));
        if (!selected || !spin || !selected->isChecked()) continue;
        const QString category = spin->property("category").toString();
        if (category == "Десерты") add_role("Кондитер");
    }
    return result;
}
void OrderDialog::update_total(){
    for(int i=0;i<service_table_->rowCount();++i){
        auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3));
        const QString name=cb->property("item_name").toString();
        const double base=cb->property("base_price").toDouble();
        const bool per_guest=is_guest_based_service(name);
        const double rate=per_guest?guest_based_rate(name,base,guest_spin_->value()):base;
        service_table_->item(i,1)->setText(per_guest?QString("%1 BYN / гость").arg(rate,0,'f',2):QString("%1 BYN").arg(rate,0,'f',2));
        service_table_->item(i,2)->setText(QString("%1 BYN").arg(rate*(per_guest?guest_spin_->value():1),0,'f',2));
    }
    total_label_->setText(QString("Итого: %1 BYN").arg(calculate_total(),0,'f',2));
}
Order OrderDialog::create_order(int id) const {
    if(client_combo_->count()==0) throw ValidationException("Сначала добавьте клиента");
    const QDate event_date = QDate::fromString(date_edit_->text().trimmed(), "dd.MM.yyyy");
    if (!event_date.isValid() || event_date.toString("dd.MM.yyyy") != date_edit_->text().trimmed())
        throw ValidationException("Введите дату в формате ДД.ММ.ГГГГ.");
    if (event_date < QDate::currentDate())
        throw ValidationException("Дата мероприятия не может быть раньше сегодняшнего дня.");
    QVector<OrderLine> lines;
    for(int i=0;i<dish_table_->rowCount();++i){
        auto* selected=qobject_cast<QCheckBox*>(dish_table_->cellWidget(i,3));
        auto* s=qobject_cast<QSpinBox*>(dish_table_->cellWidget(i,4));
        if(selected->isChecked())
            lines.append({s->property("item_name").toString(),s->value(),s->property("unit_price").toDouble()});
    }
    for(int i=0;i<service_table_->rowCount();++i){
        auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3));
        if(cb->isChecked()){
            const QString name=cb->property("item_name").toString();
            const double base=cb->property("base_price").toDouble();
            const bool per_guest=is_guest_based_service(name);
            const double rate=per_guest?guest_based_rate(name,base,guest_spin_->value()):base;
            lines.append({name,per_guest?guest_spin_->value():1,rate});
        }
    }
    return Order(id,client_combo_->currentData().toInt(),client_combo_->currentText(),event_date,event_combo_->currentText(),street_edit_->text().trimmed() + ", дом " + house_edit_->text().trimmed(),guest_spin_->value(),existing_order_?existing_order_->status():"Новый",lines,assigned_employees());
}
