/*
 * Визуализация сортировок — Qt 5.15
 * Односвязный список
 * Алгоритмы: Bubble Sort, Insertion Sort (из 3-й лабораторной)
 */

#include <QApplication>
#include <QWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>
#include <algorithm>

struct Node {
    int   value;
    Node* next;
};

enum VisPhase {
    PhaseMove,
    PhaseBlink,
    PhaseAction
};

struct State {
    Node* head;
    int   size;
    int   maxValue;

    int   algo;
    int   genMin;
    int   genMax;
    int   arrayType;

    int   pass;
    Node* iNode;
    Node* jNode;
    Node* minNode;
    int   key;
    bool  innerStarted;

    Node* comparing1;
    Node* comparing2;

    VisPhase phase;
    int      blinkLeft;

    int   comparisons;
    int   swaps;

    bool  running;
    bool  finished;
    int   speedMs;
};

State g;

// ---------- Для списка ----------

Node* createNode(int value)
{
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n;
}

// Двойной указатель нужен, чтобы обнулить *head после удаления.
void clearList(Node** head)
{
    Node* cur = *head;
    while (cur != nullptr) {
        Node* next = cur->next;
        delete cur;
        cur = next;
    }
    *head = nullptr;
}

void buildListFromArray(Node** head, int *mas, int size)
{
    *head = nullptr;
    Node* tail = nullptr;
    for (int i = 0; i < size; i++) {
        Node* n = createNode(mas[i]);
        if (*head == nullptr) {
            *head = n;
            tail = n;
        } else {
            tail->next = n;
            tail = n;
        }
    }
}

int findMax(Node* head)
{
    if (!head) return 1;
    int m = head->value;
    for (Node* p = head->next; p; p = p->next)
        if (p->value > m) m = p->value;
    return m;
}

// ---------- Генерация данных ----------

void generateNewData()
{
    const int SIZE = 16;
    int* arr = new int[SIZE];

    for (int i = 0; i < SIZE; i++) {
        if (g.arrayType == 0) {
            arr[i] = g.genMin + QRandomGenerator::global()->bounded(g.genMax - g.genMin + 1);
        } else if (g.arrayType == 1) {
            arr[i] = g.genMax - i;
            if (arr[i] < g.genMin) arr[i] = g.genMin;
        } else if (g.arrayType == 2) {
            arr[i] = g.genMin + i;
            if (arr[i] > g.genMax) arr[i] = g.genMax;
        } else {
            arr[i] = g.genMin + (i % 3);
        }
    }

    clearList(&g.head);
    buildListFromArray(&g.head, arr, SIZE);

    g.size = SIZE;
    g.maxValue = findMax(g.head);
    if (g.maxValue < 1) g.maxValue = 1;

    delete[] arr;
}

// ---------- Сброс состояния ----------

void resetAlgorithmState()
{
    g.pass         = 0;
    g.iNode        = g.head;
    g.jNode        = nullptr;
    g.minNode      = nullptr;
    g.key          = 0;
    g.innerStarted = false;

    g.comparing1   = nullptr;
    g.comparing2   = nullptr;

    g.phase        = PhaseMove;
    g.blinkLeft    = 0;

    g.comparisons  = 0;
    g.swaps        = 0;

    g.running      = false;
    g.finished     = false;
}

void startBlink(Node* a, Node* b)
{
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;
    g.phase      = PhaseBlink;
}

// ---------- Bubble ----------

bool stepBubble()
{
    if (!g.head || g.size < 2) return true;

    if (g.phase == PhaseMove) {
        if (!g.innerStarted) {
            g.jNode = g.head;
            g.innerStarted = true;
            return false;
        }
        if (g.jNode && g.jNode->next) {
            startBlink(g.jNode, g.jNode->next);
            return false;
        }
        g.pass++;
        g.innerStarted = false;
        g.jNode = nullptr;
        g.comparing1 = g.comparing2 = nullptr;
        if (g.pass >= g.size - 1) return true;
        g.phase = PhaseMove;
        return false;
    }

    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode;
        g.comparing2 = g.jNode->next;
        g.comparisons++;
        if (g.jNode->value > g.jNode->next->value) {
            std::swap(g.jNode->value, g.jNode->next->value);
            g.swaps++;
        }
        g.jNode = g.jNode->next;
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;
        return false;
    }

    return false;
}

// ---------- Insertion (твоя сортировка вставками) ----------

bool stepInsertion()
{
    if (!g.head || g.size < 2) return true;

    // --- PhaseMove: двигаем i ---
    if (g.phase == PhaseMove) {
        if (!g.innerStarted) {
            if (g.pass == 0) {
                g.iNode = g.head->next;
            } else {
                g.iNode = g.iNode ? g.iNode->next : nullptr;
            }
            if (!g.iNode) return true;

            g.key = g.iNode->value;
            g.innerStarted = true;
            return false;
        }

        // Ищем jNode — узел перед iNode
        Node* prev = nullptr;
        Node* cur = g.head;
        while (cur && cur != g.iNode) {
            prev = cur;
            cur = cur->next;
        }

        if (prev) {
            g.jNode = prev;
            startBlink(g.jNode, g.iNode);
            return false;
        } else {
            g.pass++;
            g.innerStarted = false;
            return false;
        }
    }

    // --- PhaseAction: сравнение и сдвиг ---
    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode;
        g.comparing2 = g.iNode;
        g.comparisons++;

        if (g.jNode->value > g.key) {
            std::swap(g.jNode->value, g.iNode->value);
            g.swaps++;

            // iNode теперь на месте jNode; jNode идёт назад
            g.iNode = g.jNode;

            Node* prev = nullptr;
            Node* cur = g.head;
            while (cur && cur != g.jNode) {
                prev = cur;
                cur = cur->next;
            }

            if (prev) {
                g.jNode = prev;
                g.phase = PhaseMove;
                return false;
            } else {
                g.pass++;
                g.innerStarted = false;
                g.phase = PhaseMove;
                return false;
            }
        } else {
            g.pass++;
            g.innerStarted = false;
            g.phase = PhaseMove;
            return false;
        }
    }

    return false;
}

// ---------- Отрисовка ----------

void drawBars(QPainter &p, int w, int h)
{
    p.fillRect(0, 0, w, h, QColor(24, 24, 30));

    if (!g.head || g.size == 0) return;

    int gap = 3;
    int barW = (w - 24) / g.size - gap;
    if (barW < 6) barW = 6;

    int maxH = h - 52;
    int x = 12;
    bool blinkOn = (g.blinkLeft % 2 == 1);

    for (Node* node = g.head; node; node = node->next) {
        int barH = (node->value * maxH) / g.maxValue;
        if (barH < 4) barH = 4;
        int y = h - barH - 32;

        QColor color(55, 140, 210);

        if (node == g.jNode) color = QColor(240, 190, 40);
        if (node == g.iNode) color = QColor(45, 185, 85);
        if (node == g.comparing1 || node == g.comparing2) {
            if (g.phase == PhaseBlink && g.blinkLeft > 0)
                color = blinkOn ? QColor(255, 65, 65) : QColor(90, 30, 30);
            else
                color = QColor(230, 60, 60);
        }

        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, barW, barH, 4, 4);

        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("Segoe UI", 9));
        p.drawText(x - 1, h - 24, barW + 2, 18,
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(node->value));

        x += barW + gap;
    }

    p.setPen(QColor(160, 160, 160));
    p.setFont(QFont("Segoe UI", 10));
    p.drawText(12, 18, "Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение");
}

// ---------- Виджеты ----------

class Canvas : public QWidget
{
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(330);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        drawBars(p, width(), height());
    }
};

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowTitle("Визуализация сортировок — Bubble & Insertion (Qt 5.15)");
        resize(960, 660);

        comboAlgo = new QComboBox;
        comboAlgo->addItem("Bubble Sort");
        comboAlgo->addItem("Insertion Sort");

        comboType = new QComboBox;
        comboType->addItem("Случайный");
        comboType->addItem("Обратный порядок");
        comboType->addItem("Почти отсортированный");
        comboType->addItem("Мало уникальных");

        spinMin = new QSpinBox;
        spinMin->setRange(1, 999);
        spinMin->setValue(5);
        spinMin->setPrefix("от ");

        spinMax = new QSpinBox;
        spinMax->setRange(1, 999);
        spinMax->setValue(99);
        spinMax->setPrefix("до ");

        btnGenerate = new QPushButton("Сгенерировать");

        sliderSpeed = new QSlider(Qt::Horizontal);
        sliderSpeed->setRange(50, 800);
        sliderSpeed->setValue(220);
        sliderSpeed->setMinimumWidth(150);
        lblSpeed = new QLabel("220 мс");

        btnStart = new QPushButton("Старт");
        btnPause = new QPushButton("Пауза");
        btnReset = new QPushButton("Сброс");

        statsLabel = new QLabel;
        statsLabel->setStyleSheet("font-size: 14px; color: #e0e0e0; padding: 4px;");

        canvas = new Canvas;

        QHBoxLayout *row1 = new QHBoxLayout;
        row1->addWidget(new QLabel("Алгоритм:"));
        row1->addWidget(comboAlgo);
        row1->addSpacing(12);
        row1->addWidget(new QLabel("Тип:"));
        row1->addWidget(comboType);
        row1->addSpacing(8);
        row1->addWidget(spinMin);
        row1->addWidget(spinMax);
        row1->addWidget(btnGenerate);
        row1->addStretch();

        QHBoxLayout *row2 = new QHBoxLayout;
        row2->addWidget(new QLabel("Скорость:"));
        row2->addWidget(sliderSpeed);
        row2->addWidget(lblSpeed);
        row2->addSpacing(20);
        row2->addWidget(btnStart);
        row2->addWidget(btnPause);
        row2->addWidget(btnReset);
        row2->addStretch();

        QVBoxLayout *mainLay = new QVBoxLayout(this);
        mainLay->addLayout(row1);
        mainLay->addLayout(row2);
        mainLay->addWidget(statsLabel);
        mainLay->addWidget(canvas, 1);

        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &MainWindow::onTimer);
        connect(btnStart,    &QPushButton::clicked, this, &MainWindow::onStart);
        connect(btnPause,    &QPushButton::clicked, this, &MainWindow::onPause);
        connect(btnReset,    &QPushButton::clicked, this, &MainWindow::onReset);
        connect(btnGenerate, &QPushButton::clicked, this, &MainWindow::onGenerate);
        connect(comboAlgo,   QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onAlgoChanged);
        connect(sliderSpeed, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

        g.head = nullptr;
        g.genMin = 5;
        g.genMax = 99;
        g.arrayType = 0;
        g.speedMs = 220;
        g.algo = 0;

        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
    }

    ~MainWindow() { clearList(&(g.head)); }

private slots:
    void onTimer()
    {
        if (!g.running || g.finished) return;

        if (g.phase == PhaseBlink) {
            if (g.blinkLeft > 0) {
                g.blinkLeft--;
                canvas->update();
                return;
            }
            g.phase = PhaseAction;
        }

        bool done = false;
        switch (g.algo) {
        case 0: done = stepBubble();     break;
        case 1: done = stepInsertion();  break;
        }

        updateStats();
        canvas->update();

        if (done) {
            g.finished = true;
            g.running  = false;
            timer->stop();
            btnStart->setText("Старт");
            statsLabel->setText(statsLabel->text() + "   Готово");
        }
    }

    void onStart()
    {
        if (g.finished) {
            resetAlgorithmState();
            canvas->update();
        }
        g.running  = true;
        g.finished = false;
        timer->start(g.speedMs);
        btnStart->setText("Идёт...");
    }

    void onPause()
    {
        if (!g.running) return;
        g.running = false;
        timer->stop();
        btnStart->setText("Старт");
    }

    void onReset()
    {
        timer->stop();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onGenerate()
    {
        timer->stop();
        g.genMin    = spinMin->value();
        g.genMax    = spinMax->value();
        g.arrayType = comboType->currentIndex();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onAlgoChanged(int index)
    {
        g.algo = index;
        onReset();
    }

    void onSpeedChanged(int value)
    {
        g.speedMs = value;
        lblSpeed->setText(QString("%1 мс").arg(value));
        if (g.running)
            timer->setInterval(value);
    }

private:
    void updateStats()
    {
        const char* names[] = {"Bubble", "Insertion"};
        statsLabel->setText(
            QString("[%1]   Сравнений: %2    Обменов: %3    Элементов: %4")
                .arg(names[g.algo])
                .arg(g.comparisons)
                .arg(g.swaps)
                .arg(g.size));
    }

    QComboBox   *comboAlgo;
    QComboBox   *comboType;
    QSpinBox    *spinMin;
    QSpinBox    *spinMax;
    QPushButton *btnGenerate;
    QSlider     *sliderSpeed;
    QLabel      *lblSpeed;
    QPushButton *btnStart;
    QPushButton *btnPause;
    QPushButton *btnReset;
    QLabel      *statsLabel;
    Canvas      *canvas;
    QTimer      *timer;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    MainWindow w;
    w.show();

    return app.exec();
}

#include "main.moc"
