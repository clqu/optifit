#pragma once

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Browser.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/filename.H>
#include <FL/fl_ask.H>

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Agent.h"

using namespace std;
using json = nlohmann::json;

class UI;

class MainWindow : public Fl_Window {
private:
    UI* ui;

public:
    MainWindow(int w, int h, const char* text, UI* owner)
        : Fl_Window(w, h, text), ui(owner) {}

    void resize(int x, int y, int w, int h) override;
};

class UI {
private:
    Agent agent;

    MainWindow* window = nullptr;
    Fl_Box* formPanel = nullptr;
    Fl_Box* resultPanel = nullptr;
    Fl_Box* resultTitle = nullptr;
    Fl_Box* noteTitle = nullptr;
    Fl_Box* programTitle = nullptr;
    Fl_Box* noteBox = nullptr;
    Fl_Box* statusBox = nullptr;
    Fl_Browser* exerciseList = nullptr;

    Fl_Input* ageInput = nullptr;
    Fl_Input* heightInput = nullptr;
    Fl_Input* weightInput = nullptr;
    Fl_Input* waistInput = nullptr;
    Fl_Input* neckInput = nullptr;
    Fl_Input* sportInput = nullptr;
    Fl_Input* fatInput = nullptr;
    Fl_Input* imageInput = nullptr;

    Fl_Choice* goalChoice = nullptr;
    Fl_Choice* activityChoice = nullptr;

    Fl_Box* metricCard[4] = {};
    Fl_Box* metricTitle[4] = {};
    Fl_Box* metricValue[4] = {};
    int tableColumns[7] = {};
    vector<string> youtubeLinks;

    static UI* app;

    friend class MainWindow;

public:
    void start() {
        app = this;

        Fl::scheme("gtk+");
        Fl::visible_focus(0);

        window = new MainWindow(980, 680, "OptiFit", this);
        window->color(fl_rgb_color(246, 247, 249));

        createScreen();

        window->end();
        window->size_range(900, 640);
        window->resizable(resultPanel);
        layout();
        window->show();

        Fl::run();
    }

private:
    void createScreen() {
        title("OptiFit", 24, 18, 250, 30, 24);
        label("Kişisel bilgilerini gir, planını oluştur.", 24, 52, 380, 24);

        formPanel = panel(16, 82, 390, 570);
        resultPanel = panel(430, 82, 526, 570);

        title("Bilgiler", 40, 108, 180, 24, 18);

        makeField("Yaş", ageInput, 40, 150, "30");
        makeField("Boy (cm)", heightInput, 230, 150, "180");
        makeField("Kilo (kg)", weightInput, 40, 220, "80");
        makeField("Bel (cm)", waistInput, 230, 220, "90");
        makeField("Boyun (cm)", neckInput, 40, 290, "40");
        makeField("Haftalık spor (saat)", sportInput, 230, 290, "3");

        label("Hedef", 40, 362, 180, 20);
        goalChoice = new Fl_Choice(40, 385, 170, 32);
        goalChoice->add("Kilo koruma");
        goalChoice->add("Kilo verme");
        goalChoice->add("Kas kazanma");
        goalChoice->value(0);

        label("Aktivite", 230, 362, 180, 20);
        activityChoice = new Fl_Choice(230, 385, 170, 32);
        activityChoice->add("Hareketsiz");
        activityChoice->add("Hafif aktif");
        activityChoice->add("Orta aktif");
        activityChoice->add("Aktif");
        activityChoice->value(2);

        makeField("Yağ oranı (opsiyonel)", fatInput, 40, 440, "");

        label("Fotoğraf", 40, 512, 180, 20);
        imageInput = new Fl_Input(40, 535, 270, 32);

        Fl_Button* imageButton = new Fl_Button(320, 535, 80, 32, "Seç");
        imageButton->callback(selectImage);

        Fl_Button* generateButton = new Fl_Button(40, 574, 360, 38, "Program oluştur");
        generateButton->callback(createPlan);

        resultTitle = title("Sonuç", 454, 108, 160, 24, 18);

        makeMetric(0, "Hedef");
        makeMetric(1, "Yağ oranı");
        makeMetric(2, "Kalori");
        makeMetric(3, "Egzersiz");

        noteTitle = label("OptiFit notu", 454, 330, 180, 20);
        noteBox = new Fl_Box(454, 354, 470, 90, "");
        noteBox->box(FL_FLAT_BOX);
        noteBox->color(fl_rgb_color(242, 244, 247));
        noteBox->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
        noteBox->labelsize(13);

        programTitle = label("Program tablosu", 454, 466, 180, 20);

        exerciseList = new Fl_Browser(454, 490, 470, 138);
        exerciseList->box(FL_FLAT_BOX);
        exerciseList->color(fl_rgb_color(242, 244, 247));
        exerciseList->textsize(13);
        exerciseList->column_char('\t');
        exerciseList->format_char('@');
        exerciseList->type(FL_HOLD_BROWSER);
        exerciseList->callback(openYoutube);

        statusBox = new Fl_Box(620, 108, 300, 24, "Program bekleniyor");
        statusBox->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
        statusBox->labelsize(12);
        statusBox->labelcolor(fl_rgb_color(90, 90, 90));

        clearResult();
    }

    Fl_Box* panel(int x, int y, int w, int h) {
        Fl_Box* box = new Fl_Box(x, y, w, h);
        box->box(FL_FLAT_BOX);
        box->color(fl_rgb_color(250, 251, 252));
        return box;
    }

    Fl_Box* card(int x, int y, int w, int h) {
        Fl_Box* box = new Fl_Box(x, y, w, h);
        box->box(FL_FLAT_BOX);
        box->color(fl_rgb_color(242, 244, 247));
        return box;
    }

    void makeMetric(int index, const char* name) {
        metricCard[index] = card(454, 150, 200, 76);

        metricTitle[index] = new Fl_Box(466, 160, 160, 18, name);
        metricTitle[index]->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        metricTitle[index]->labelsize(12);
        metricTitle[index]->labelcolor(fl_rgb_color(90, 90, 90));

        metricValue[index] = new Fl_Box(466, 184, 160, 28, "-");
        metricValue[index]->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        metricValue[index]->labelfont(FL_BOLD);
        metricValue[index]->labelsize(17);
    }

    void makeField(const char* text, Fl_Input*& input, int x, int y, const char* value) {
        label(text, x, y, 180, 20);
        input = new Fl_Input(x, y + 23, 170, 32);
        input->value(value);
    }

    Fl_Box* label(const char* text, int x, int y, int w, int h) {
        Fl_Box* box = new Fl_Box(x, y, w, h, text);
        box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        box->labelsize(13);
        return box;
    }

    Fl_Box* title(const char* text, int x, int y, int w, int h, int size) {
        Fl_Box* box = new Fl_Box(x, y, w, h, text);
        box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        box->labelfont(FL_BOLD);
        box->labelsize(size);
        return box;
    }

    void layout() {
        if (!resultPanel) {
            return;
        }

        int w = window->w();
        int h = window->h();
        int rightX = 430;
        int rightY = 82;
        int rightW = w - rightX - 24;
        int rightH = h - rightY - 24;

        if (rightW < 420) {
            rightW = 420;
        }

        if (rightH < 520) {
            rightH = 520;
        }

        formPanel->resize(16, 82, 390, h - 106);
        resultPanel->resize(rightX, rightY, rightW, rightH);
        resultTitle->resize(rightX + 24, 108, 160, 24);
        statusBox->resize(rightX + rightW - 324, 108, 300, 24);

        int cardGap = 14;
        int cardW = (rightW - 72) / 2;
        int cardH = 76;
        int cardX = rightX + 24;
        int cardY = 150;

        for (int i = 0; i < 4; i++) {
            int col = i % 2;
            int row = i / 2;
            int x = cardX + col * (cardW + cardGap);
            int y = cardY + row * (cardH + cardGap);

            metricCard[i]->resize(x, y, cardW, cardH);
            metricTitle[i]->resize(x + 12, y + 10, cardW - 24, 18);
            metricValue[i]->resize(x + 12, y + 34, cardW - 24, 28);
        }

        noteTitle->resize(rightX + 24, 330, 180, 20);
        noteBox->resize(rightX + 24, 354, rightW - 48, 90);
        programTitle->resize(rightX + 24, 466, 180, 20);
        exerciseList->resize(rightX + 24, 490, rightW - 48, rightH - 432);

        int tableW = rightW - 48;

        tableColumns[0] = 34;
        tableColumns[1] = tableW - 314;
        tableColumns[2] = 60;
        tableColumns[3] = 100;
        tableColumns[4] = 50;
        tableColumns[5] = 70;
        tableColumns[6] = 0;

        if (tableColumns[1] < 90) {
            tableColumns[1] = 90;
        }

        exerciseList->column_widths(tableColumns);

        window->redraw();
    }

    static void selectImage(Fl_Widget*, void*) {
        Fl_Native_File_Chooser chooser;
        chooser.title("Fotoğraf seç");
        chooser.type(Fl_Native_File_Chooser::BROWSE_FILE);
        chooser.filter("Resimler\t*.{jpg,jpeg,png,webp}");

        if (chooser.show() == 0) {
            app->imageInput->value(chooser.filename());
        }
    }

    static void createPlan(Fl_Widget*, void*) {
        app->generate();
    }

    static void openYoutube(Fl_Widget*, void*) {
        app->openSelectedYoutube();
    }

    void openSelectedYoutube() {
        int selectedRow = exerciseList->value();
        int exerciseIndex = selectedRow - 2;
        int linkX = exerciseList->x();

        for (int i = 0; i < 5; i++) {
            linkX += tableColumns[i];
        }

        if (Fl::event_x() < linkX) {
            return;
        }

        if (selectedRow <= 1) {
            return;
        }

        if (exerciseIndex < 0 || exerciseIndex >= (int)youtubeLinks.size()) {
            return;
        }

        string url = youtubeLinks[exerciseIndex];

        if (url.empty() || url == "-") {
            fl_alert("Bu egzersiz için YouTube linki yok.");
            return;
        }

        char message[256];

        if (!fl_open_uri(url.c_str(), message, sizeof(message))) {
            fl_alert("YouTube açılamadı: %s", message);
        }
    }

    void generate() {
        try {
            string imagePath = imageInput->value();

            if (imagePath.empty()) {
                fl_alert("Fotoğraf seçmelisin.");
                return;
            }

            showWaiting();
            Fl::check();

            int yas = stoi(ageInput->value());
            double boy = stod(heightInput->value());
            double kilo = stod(weightInput->value());
            double bel = stod(waistInput->value());
            double boyun = stod(neckInput->value());
            int haftalikSaat = stoi(sportInput->value());

            string hedef = goalChoice->text(goalChoice->value());
            string aktivite = activityChoice->text(activityChoice->value());

            double yagOrani = -1;

            if (string(fatInput->value()).length() > 0) {
                yagOrani = stod(fatInput->value());
            }

            json result = agent.ask(
                imagePath,
                yas,
                boy,
                kilo,
                bel,
                boyun,
                haftalikSaat * 60,
                hedef,
                aktivite,
                yagOrani
            );

            showResult(result);
        } catch (...) {
            fl_alert("Girdileri kontrol et.");
        }
    }

    void clearResult() {
        setMetric(0, "-");
        setMetric(1, "-");
        setMetric(2, "-");
        setMetric(3, "-");
        noteBox->copy_label("Program oluşturulduğunda OptiFit notu burada görünecek.");
        exerciseList->clear();
        youtubeLinks.clear();
        addTableHeader();
    }

    void showWaiting() {
        clearResult();
        statusBox->copy_label("Plan oluşturuluyor...");
        noteBox->copy_label("OptiFit planı hazırlanıyor. Lütfen bekle.");
    }

    void showResult(const json& result) {
        if (result.contains("error")) {
            statusBox->copy_label("Hata oluştu");
            string message = result.value("message", string("Bilinmeyen hata"));
            noteBox->copy_label(message.c_str());
            exerciseList->clear();
            youtubeLinks.clear();
            return;
        }

        statusBox->copy_label("Plan hazır");
        setMetric(0, valueText(result, "hedef"));
        string fat = valueText(result, "yagOrani");

        if (fat != "-") {
            fat += "%";
        }

        setMetric(1, fat);
        setMetric(2, valueText(result, "hedefKalori"));

        int exerciseCount = 0;

        if (result.contains("egzersizler") && result["egzersizler"].is_array()) {
            exerciseCount = (int)result["egzersizler"].size();
        }

        setMetric(3, to_string(exerciseCount));
        noteBox->copy_label(valueText(result, "aiNotu").c_str());
        fillExerciseList(result);
    }

    void fillExerciseList(const json& result) {
        exerciseList->clear();
        youtubeLinks.clear();
        addTableHeader();

        if (!result.contains("egzersizler") || !result["egzersizler"].is_array()) {
            exerciseList->add("-\tEgzersiz bulunamadı.\t-\t-\t-\t-");
            return;
        }

        for (int i = 0; i < result["egzersizler"].size(); i++) {
            json item = result["egzersizler"][i];
            string row;

            row += to_string(i + 1);
            row += "\t";
            row += valueText(item, "name");
            row += "\t";
            row += valueText(item, "durationMinutes") + " dk";
            row += "\t";
            row += valueText(item, "category");
            row += "\t";
            row += valueText(item, "efficiencyScore");
            row += "\t@C4Aç";

            exerciseList->add(row.c_str());
            youtubeLinks.push_back(valueText(item, "youtubeUrl"));
        }
    }

    void addTableHeader() {
        exerciseList->add("@bNo\t@bEgzersiz\t@bSüre\t@bKategori\t@bSkor\t@bVideo");
    }

    void setMetric(int index, const string& value) {
        metricValue[index]->copy_label(value.c_str());
    }

    string valueText(const json& object, const string& key) {
        if (!object.contains(key)) {
            return "-";
        }

        if (object[key].is_string()) {
            return object[key].get<string>();
        }

        return object[key].dump();
    }
};

void MainWindow::resize(int x, int y, int w, int h) {
    Fl_Window::resize(x, y, w, h);

    if (ui) {
        ui->layout();
    }
}

UI* UI::app = nullptr;
