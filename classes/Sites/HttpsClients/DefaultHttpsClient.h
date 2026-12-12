#pragma once
#include "IHttpsClient.h"
#include <QNetworkAccessManager>
#include <QUrl>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

class DefaultHttpsClient : public IHttpsClient {
public:
    DefaultHttpsClient() = default;
    ~DefaultHttpsClient() override = default;

    std::string getInfo(const QUrl& url) override;

private:
    QNetworkAccessManager& getManagerForCurrentThread();

    std::unordered_map<std::thread::id, std::unique_ptr<QNetworkAccessManager>> managers;
    std::mutex managersMtx;
};
