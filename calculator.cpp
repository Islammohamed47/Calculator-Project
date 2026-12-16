#include "calculator.h"

#include <QGridLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QWidget>
#include <QFont>
#include <QMessageBox>
#include <QRegularExpression>

#include <stdexcept>
#include <cstdlib>
#include <cctype>

class ExpressionParser
{
public:
    explicit ExpressionParser(const std::string &text)
        : input(text), pos(0) {}

    double parse()
    {
        double result = expression();
        skipSpaces();

        if (pos != input.size())
            throw std::runtime_error("Invalid expression");

        return result;
    }

private:
    std::string input;
    std::size_t pos;

    void skipSpaces()
    {
        while (pos < input.size() &&
               std::isspace(static_cast<unsigned char>(input[pos])))
            ++pos;
    }

    double expression()
    {
        double result = term();

        while (true)
        {
            skipSpaces();

            if (pos >= input.size())
                break;

            char op = input[pos];

            if (op == '+')
            {
                ++pos;
                result += term();
            }
            else if (op == '-')
            {
                ++pos;
                result -= term();
            }
            else
                break;
        }

        return result;
    }

    double term()
    {
        double result = unary();

        while (true)
        {
            skipSpaces();

            if (pos >= input.size())
                break;

            char op = input[pos];

            if (op == '*')
            {
                ++pos;
                result *= unary();
            }
            else if (op == '/')
            {
                ++pos;
                double divisor = unary();

                if (divisor == 0.0)
                    throw std::runtime_error("Cannot divide by zero");

                result /= divisor;
            }
            else
                break;
        }

        return result;
    }

    double unary()
    {
        skipSpaces();

        if (pos < input.size() && input[pos] == '+')
        {
            ++pos;
            return unary();
        }

        if (pos < input.size() && input[pos] == '-')
        {
            ++pos;
            return -unary();
        }

        return primary();
    }

    double primary()
    {
        skipSpaces();

        if (pos >= input.size())
            throw std::runtime_error("Incomplete expression");

        if (input[pos] == '(')
        {
            ++pos;
            double result = expression();
            skipSpaces();

            if (pos >= input.size() || input[pos] != ')')
                throw std::runtime_error("Missing closing parenthesis");

            ++pos;
            return result;
        }

        const char *start = input.c_str() + pos;
        char *end = nullptr;
        double value = std::strtod(start, &end);

        if (end == start)
            throw std::runtime_error("Invalid number");

        pos += static_cast<std::size_t>(end - start);
        return value;
    }
};

Calculator::Calculator(QWidget *parent)
    : QMainWindow(parent), display(nullptr)
{
    createUi();
}

void Calculator::createUi()
{
    setWindowTitle("My Calculator");
    setFixedSize(360, 510);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(12);

    display = new QLineEdit;
    display->setObjectName("display");
    display->setReadOnly(true);
    display->setAlignment(Qt::AlignRight);
    display->setPlaceholderText("0");
    display->setMinimumHeight(82);
    display->setMaxLength(120);

    QFont displayFont("Segoe UI", 25, QFont::DemiBold);
    display->setFont(displayFont);
    mainLayout->addWidget(display);

    auto *grid = new QGridLayout;
    grid->setSpacing(9);

    mainLayout->addLayout(grid);

    const QString buttons[5][4] = {
        {"AC", "(", ")", "÷"},
        {"7", "8", "9", "×"},
        {"4", "5", "6", "−"},
        {"1", "2", "3", "+"},
        {"⌫", "0", ".", "="}
    };

    for (int row = 0; row < 5; ++row)
    {
        for (int col = 0; col < 4; ++col)
            addButton(buttons[row][col], row, col);
    }



    setStyleSheet(R"(
        QMainWindow {
            background-color: #17191f;
        }
        QLineEdit {
            background-color: #242832;
            color: #ffffff;
            border: 1px solid #343a46;
            border-radius: 12px;
            padding: 12px;
        }
        QPushButton {
            background-color: #292e39;
            color: #f3f4f6;
            border: none;
            border-radius: 12px;
            min-height: 64px;
            font: 600 18px "Segoe UI";
        }
        QPushButton:hover {
            background-color: #3a4150;
        }
        QPushButton:pressed {
            background-color: #4b5563;
        }
        QPushButton[role="operator"] {
            background-color: #39465d;
            color: #a9c7ff;
        }
        QPushButton[role="special"] {
            background-color: #493b32;
            color: #ffc58f;
        }
        QPushButton[role="equals"] {
            background-color: #2776d2;
            color: white;
        }
    )");
}

void Calculator::addButton(const QString &text, int row, int column,
                           int rowSpan, int columnSpan)
{
    auto *button = new QPushButton(text, this);
    button->setCursor(Qt::PointingHandCursor);

    if (text == "=")
        button->setProperty("role", "equals");
    else if (text == "AC" || text == "⌫")
        button->setProperty("role", "special");
    else if (text == "+" || text == "−" || text == "×" || text == "÷"
             || text == "(" || text == ")")
        button->setProperty("role", "operator");

    connect(button, &QPushButton::clicked,
            this, &Calculator::onButtonClicked);

    auto *grid = qobject_cast<QGridLayout *>(
        centralWidget()->layout()->itemAt(1)->layout());

    if (grid)
        grid->addWidget(button, row, column, rowSpan, columnSpan);
}

void Calculator::onButtonClicked()
{
    auto *button = qobject_cast<QPushButton *>(sender());
    if (button)
        handleButton(button->text());
}

void Calculator::handleButton(const QString &text)
{
    QString current = display->text();

    if (text == "AC")
    {
        display->clear();
        return;
    }

    if (text == "⌫")
    {
        current.chop(1);
        display->setText(current);
        return;
    }

    if (text == "=")
    {
        if (current.isEmpty())
            return;

        try
        {
            double result = evaluateExpression(current);
            display->setText(QString::number(result, 'g', 12));
        }
        catch (const std::exception &e)
        {
            QMessageBox::warning(this, "Calculation error",
                                 QString::fromUtf8(e.what()));
        }
        return;
    }

    QString inserted = text;
    if (inserted == "×") inserted = "*";
    if (inserted == "÷") inserted = "/";
    if (inserted == "−") inserted = "-";

    display->setText(current + inserted);
}

double Calculator::evaluateExpression(const QString &expression)
{
    ExpressionParser parser(expression.toStdString());
    return parser.parse();
}
