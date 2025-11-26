#pragma once

#include "event.hpp"

#include <string>
#include <vector>

namespace lob {

class EventStream {
public:
    static std::vector<OrderEvent> from_csv(const std::string& file_path);
};

} // namespace lob
