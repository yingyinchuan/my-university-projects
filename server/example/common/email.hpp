// EmailClient.hpp
#pragma once
#include <string>
#include <vector>
#include <curl/curl.h>
#include <cstring>

class EmailClient {
public:
    EmailClient(const std::string& smtp_server,
        const std::string& username,
        const std::string& password)
        : smtp_server_(smtp_server),
        username_(username),
        password_(password) {
        curl_global_init(CURL_GLOBAL_ALL);
    }

    ~EmailClient() {
        curl_global_cleanup();
    }

    bool send(const std::string& to,
        const std::string& subject,
        const std::string& body) const {
        CURL* curl = curl_easy_init();
        if (!curl) return false;

        struct curl_slist* recipients = nullptr;
        recipients = curl_slist_append(recipients, to.c_str());

        std::string payload = buildMessage(to, subject, body);
        PayloadData data = { payload.c_str(), 0 };

        curl_easy_setopt(curl, CURLOPT_URL, smtp_server_.c_str());
        curl_easy_setopt(curl, CURLOPT_USERNAME, username_.c_str());
        curl_easy_setopt(curl, CURLOPT_PASSWORD, password_.c_str());
        curl_easy_setopt(curl, CURLOPT_MAIL_FROM, username_.c_str());
        curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, recipients);
        curl_easy_setopt(curl, CURLOPT_READFUNCTION, &readCallback);
        curl_easy_setopt(curl, CURLOPT_READDATA, &data);
        curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
        curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);

        CURLcode res = curl_easy_perform(curl);
        bool ok = (res == CURLE_OK);
        if (!ok) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n",
                curl_easy_strerror(res));
        }

        curl_slist_free_all(recipients);
        curl_easy_cleanup(curl);
        return ok;
    }

private:
    struct PayloadData {
        const char* data;
        size_t offset;
    };

    static size_t readCallback(void* ptr,
        size_t size,
        size_t nmemb,
        void* userp) {
        PayloadData* p = static_cast<PayloadData*>(userp);
        size_t remain = strlen(p->data) - p->offset;
        size_t len = std::min(size * nmemb, remain);
        memcpy(ptr, p->data + p->offset, len);
        p->offset += len;
        return len;
    }

    std::string buildMessage(const std::string& to,
        const std::string& subject,
        const std::string& body) const {
        return "To: " + to + "\r\n"
            + "From: " + username_ + "\r\n"
            + "Subject: " + subject + "\r\n"
            + "Content-Type: text/plain; charset=UTF-8\r\n\r\n"
            + body;
    }

    std::string smtp_server_;
    std::string username_;
    std::string password_;
};