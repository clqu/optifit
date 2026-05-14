#pragma once
#define CURL_STATICLIB
#include <iostream>
#include <string>
#include <vector>
#include <curl/curl.h>

using namespace std;

class Request {
private:
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, string* output) {
        size_t totalSize = size * nmemb;
        output->append((char*)contents, totalSize);
        return totalSize;
    }

public:
    string send(
        const string& url,
        const string& method = "GET",
        const vector<string>& headers = {},
        const string& body = ""
    ) {
        CURL* curl = curl_easy_init();
        string response;

        if (!curl) {
            cerr << "Curl başlatılamadı" << endl;
            return "";
        }

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        struct curl_slist* headerList = nullptr;

        for (const string& header : headers) {
            headerList = curl_slist_append(headerList, header.c_str());
        }

        if (headerList) {
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headerList);
        }

        if (method == "POST") {
            curl_easy_setopt(curl, CURLOPT_POST, 1L);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        } else if (method == "PUT" || method == "PATCH") {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        } else if (method != "GET") {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
        }

        CURLcode res = curl_easy_perform(curl);

        if (res != CURLE_OK) {
            cerr << "cURL Error: " << curl_easy_strerror(res) << endl;
        }

        if (headerList) {
            curl_slist_free_all(headerList);
        }

        curl_easy_cleanup(curl);

        return response;
    }
};