#include "FlatFounder.h"
#include <barrier>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include "Settings/SettingsSingltons.h"

FlatFounder::FlatFounder(std::unique_ptr<IReader> flatFilters_, std::vector<std::unique_ptr<ISites>> sites_,
                                std::unique_ptr<IConverter<FlatFilters, std::string>> flatFilterConverter_,
                             std::vector<std::unique_ptr<IPresentater>> presentaters_) :

                                        flatFilters(std::move(flatFilters_)),
                                        sites(std::move(sites_)),
                                        flatFilterConverter(std::move(flatFilterConverter_)),
                                        presentaters(std::move(presentaters_))
{}


void FlatFounder::start() {
    if (sites.empty()) return;

    std::vector<Result> result;
    std::mutex resultMtx;
    auto iterStart = std::chrono::high_resolution_clock::now();

    auto onIterationComplete = [&]() noexcept {
        if (!result.empty()) {
            for (const auto& presentater : presentaters) {
                presentater->present(result);
            }
        } else {
            std::cout << "Flat Links is empty!" << std::endl;
        }

        auto iterEnd = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = iterEnd - iterStart;
        std::cout << "Iteration took: " << elapsed.count() << " ms" << std::endl;

        result.clear();
        int periodMin = SettingsSingltons::instance().getSettings().periodTimeMin;
        std::this_thread::sleep_for(std::chrono::minutes(periodMin));

        iterStart = std::chrono::high_resolution_clock::now();
        filters = flatFilterConverter->convert(flatFilters->getData());
    };

    filters = flatFilterConverter->convert(flatFilters->getData());

    std::barrier syncPoint(static_cast<std::ptrdiff_t>(sites.size()), onIterationComplete);

    std::vector<std::thread> threads;
    threads.reserve(sites.size());

    for (const auto& site : sites) {
        ISites* rawSite = site.get();

        threads.emplace_back([rawSite, &result, &resultMtx, &syncPoint, this]() {
            for (;;) {
                std::vector<Result> converted = rawSite->getInfo(filters);

                if (!converted.empty()) {
                    std::scoped_lock lock(resultMtx);
                    result.insert(result.end(),
                                  std::make_move_iterator(converted.begin()),
                                  std::make_move_iterator(converted.end()));
                }
                syncPoint.arrive_and_wait();
            }
        });
    }

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }
}

