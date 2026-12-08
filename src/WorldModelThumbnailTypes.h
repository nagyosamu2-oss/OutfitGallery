#pragma once
#include <memory>
#include <cstddef>
namespace Gallery {
enum class ModelThumbnailOutcome {Pending,Ready,NoModel,Outside,Unavailable};
struct ModelThumbnailImage {
    std::shared_ptr<void> texture;
    unsigned width{},height{};
    std::size_t bytes{};
};
}
