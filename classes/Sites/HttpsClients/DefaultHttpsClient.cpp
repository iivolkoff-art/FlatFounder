#include "DefaultHttpsClient.h"
#include <QEventLoop>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <iostream>

QNetworkAccessManager& DefaultHttpsClient::getManagerForCurrentThread() {
    const std::thread::id tid = std::this_thread::get_id();
    std::scoped_lock lock(managersMtx);

    auto it = managers.find(tid);
    if (it == managers.end()) {
        it = managers.emplace(tid, std::make_unique<QNetworkAccessManager>()).first;
    }
    return *(it->second);
}

std::string DefaultHttpsClient::getInfo(const QUrl& url) {
    QNetworkAccessManager& manager = getManagerForCurrentThread();

    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");

    std::unique_ptr<QNetworkReply> reply(manager.get(request));
    if (!reply) {
        std::cerr << "Error: Could not create QNetworkReply" << std::endl;
        return "";
    }

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);

    QObject::connect(reply.get(), &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);

    timer.start(10000);
    loop.exec();

    if (!timer.isActive()) {
        reply->abort();
        std::cerr << "Error: Request timeout for " << url.toString().toStdString() << std::endl;
        return "";
    }
    timer.stop();

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray response = reply->readAll();
        return std::string(response.constData(), static_cast<size_t>(response.length()));
    }

    std::cerr << "Error: " << reply->errorString().toStdString() << std::endl;
    return "";
}
