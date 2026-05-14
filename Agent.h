#pragma once

#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Request.h"

using namespace std;
using json = nlohmann::json;

class Agent {
private:
    string const key = "<OPENROUTER_API_KEY>";
    string const model = "google/gemini-2.5-flash-lite";

    string systemPrompt = R"(
Sen OptiFit için çalışan profesyonel bir fitness planlama asistanısın.

Cevabı SADECE geçerli JSON olarak döndür.
Markdown kullanma.
Kod bloğu kullanma.
Açıklama yazma.
JSON dışında hiçbir karakter yazma.

Görselden kesin teşhis koyma.
Görselden kesin kilo, hastalık veya kesin yağ oranı uydurma.
Görseli sadece duruş, genel form ve egzersiz seçimini desteklemek için yorumla.

JSON şeması:
{
  "hedef": "string",
  "aktivite": "string",
  "yagOrani": number,
  "yagOraniKaynak": "kullanici | matematiksel",
  "yagOraniHesaplanan": number,
  "yagOraniAiTahmini": number,
  "hedefKalori": number,
  "aiNotu": "string",
  "egzersizler": [
    {
      "name": "string",
      "durationMinutes": number,
      "efficiencyScore": number,
      "category": "string",
      "youtubeSearchQuery": "string",
      "youtubeUrl": "string"
    }
  ]
}

Profesyonel aiNotu kuralları:
- 3-5 cümle olsun.
- Kullanıcının hedefi, aktivite seviyesi, haftalık spor süresi ve yağ oranı kaynağını yorumla.
- Görsel değerlendirmeyi kesin teşhis gibi değil, destekleyici gözlem olarak yaz.
- Güvenli ilerleme, sürdürülebilirlik ve form kontrolü vurgusu yap.
- Çok amatör ifadeler kullanma.

Egzersiz kuralları:
- egzersizler 8-12 arası olsun.
- Egzersiz isimleri Türkçe olsun.
- category Türkçe olsun.
- efficiencyScore 0-100 arası olsun.
- youtubeSearchQuery alanını AI kendisi üretmeli.
- youtubeSearchQuery Türkçe, kısa ve doğru form odaklı olsun.
- youtubeUrl şu formatta olsun:
  https://www.youtube.com/results?search_query=<youtubeSearchQuery URL encoded hali>
- Aynı kas grubuna aşırı yüklenme yapma.
- Hedefe göre kuvvet, kardiyo, merkez bölge ve mobilite dengesi kur.
- Türkçe cevap ver.
)";

    string base64Encode(const vector<unsigned char>& data) {
        static const char table[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        string encoded;
        int val = 0;
        int valb = -6;

        for (unsigned char c : data) {
            val = (val << 8) + c;
            valb += 8;

            while (valb >= 0) {
                encoded.push_back(table[(val >> valb) & 0x3F]);
                valb -= 6;
            }
        }

        if (valb > -6) {
            encoded.push_back(table[((val << 8) >> (valb + 8)) & 0x3F]);
        }

        while (encoded.size() % 4) {
            encoded.push_back('=');
        }

        return encoded;
    }

    string getMimeType(const string& path) {
        if (path.ends_with(".png")) return "image/png";
        if (path.ends_with(".jpg")) return "image/jpeg";
        if (path.ends_with(".jpeg")) return "image/jpeg";
        if (path.ends_with(".webp")) return "image/webp";

        return "image/jpeg";
    }

    string imageToDataUrl(const string& imagePath) {
        ifstream file(imagePath, ios::binary);

        if (!file) {
            return "";
        }

        vector<unsigned char> buffer(
            istreambuf_iterator<char>(file),
            {}
        );

        return "data:" + getMimeType(imagePath) + ";base64," + base64Encode(buffer);
    }

    string trim(string value) {
        while (!value.empty() && isspace((unsigned char)value.front())) {
            value.erase(value.begin());
        }

        while (!value.empty() && isspace((unsigned char)value.back())) {
            value.pop_back();
        }

        return value;
    }

    string cleanJsonContent(string content) {
        content = trim(content);

        if (content.starts_with("```json")) {
            content.erase(0, 7);
        }

        content = trim(content);

        if (content.starts_with("```")) {
            content.erase(0, 3);
        }

        content = trim(content);

        if (content.ends_with("```")) {
            content.erase(content.size() - 3);
        }

        return trim(content);
    }

    double calculateBodyFat(double boyCm, double belCm, double boyunCm) {
        if (belCm <= boyunCm || boyCm <= 0) {
            return 0;
        }

        double result =
            495.0 /
            (
                1.0324
                - 0.19077 * log10(belCm - boyunCm)
                + 0.15456 * log10(boyCm)
            )
            - 450.0;

        return round(result * 10.0) / 10.0;
    }

    json parseOpenRouterResponse(const string& raw) {
        json data = json::parse(raw);

        if (data.contains("error")) {
            return {
                {"error", true},
                {"message", data["error"].dump()},
                {"raw", data}
            };
        }

        if (!data.contains("choices") || !data["choices"].is_array() || data["choices"].empty()) {
            return {
                {"error", true},
                {"message", "choices boş geldi"},
                {"raw", data}
            };
        }

        if (
            !data["choices"][0].contains("message") ||
            !data["choices"][0]["message"].contains("content")
        ) {
            return {
                {"error", true},
                {"message", "message.content bulunamadı"},
                {"raw", data}
            };
        }

        json contentJson = data["choices"][0]["message"]["content"];

        if (contentJson.is_object()) {
            return contentJson;
        }

        if (!contentJson.is_string()) {
            return {
                {"error", true},
                {"message", "content string/object değil"},
                {"content", contentJson},
                {"raw", data}
            };
        }

        string content = cleanJsonContent(contentJson.get<string>());

        try {
            return json::parse(content);
        } catch (const exception& e) {
            return {
                {"error", true},
                {"message", e.what()},
                {"content", content},
                {"raw", data}
            };
        }
    }

public:
    json ask(
        const string& imagePath,
        int yas,
        double boyCm,
        double kiloKg,
        double belCm,
        double boyunCm,
        int haftalikSporDakika,
        const string& hedef,
        const string& aktivite,
        double yagOraniOpsiyonel = -1
    ) {
        Request req;

        string imageDataUrl = imageToDataUrl(imagePath);

        if (imageDataUrl.empty()) {
            return {
                {"error", true},
                {"message", "Resim okunamadı: " + imagePath}
            };
        }

        double yagOraniHesaplanan = calculateBodyFat(boyCm, belCm, boyunCm);

        json userData = {
            {"yas", yas},
            {"boyCm", boyCm},
            {"kiloKg", kiloKg},
            {"belCm", belCm},
            {"boyunCm", boyunCm},
            {"haftalikSporDakika", haftalikSporDakika},
            {"hedef", hedef},
            {"aktivite", aktivite}
        };

        if (yagOraniOpsiyonel >= 0) {
            userData["yagOraniKullanici"] = yagOraniOpsiyonel;
            userData["yagOraniHesaplanan"] = nullptr;
            userData["yagOraniKaynak"] = "kullanici";
        } else {
            userData["yagOraniKullanici"] = nullptr;
            userData["yagOraniHesaplanan"] = yagOraniHesaplanan;
            userData["yagOraniKaynak"] = "matematiksel";
        }

        vector<string> headers = {
            "Content-Type: application/json",
            "Authorization: Bearer " + key,
            "HTTP-Referer: http://localhost",
            "X-Title: OptiFit"
        };

        json body = {
            {"model", model},
            {"messages", {
                {
                    {"role", "system"},
                    {"content", systemPrompt}
                },
                {
                    {"role", "user"},
                    {"content", json::array({
                        {
                            {"type", "text"},
                            {"text",
                                "Aşağıdaki kullanıcı verilerine göre OptiFit JSON planı üret. "
                                "Kullanıcı verisi: " + userData.dump()
                            }
                        },
                        {
                            {"type", "image_url"},
                            {"image_url", {
                                {"url", imageDataUrl}
                            }}
                        }
                    })}
                }
            }}
        };

        string raw = req.send(
            "https://openrouter.ai/api/v1/chat/completions",
            "POST",
            headers,
            body.dump()
        );

        try {
            json result = parseOpenRouterResponse(raw);

            if (!result.contains("error")) {
                result["girdi"] = userData;
            }

            return result;
        } catch (const exception& e) {
            return {
                {"error", true},
                {"message", e.what()},
                {"raw", raw}
            };
        }
    }
};