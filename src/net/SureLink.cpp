#include "outland/net/SureLink.hpp"
#include <utility>

namespace outland::net {

void SureLink::restart(std::uint32_t id) {
    id_ = id;
    next_out_ = next_in_ = 1;
    early_.clear();
    for (auto& w : waiting_) {w.item.number = next_out_++; w.next = 0; w.wait = first_wait;}
}

bool SureLink::push(const Header& header, const std::vector<std::uint8_t>& payload) {
    if (waiting_.size() >= most_waiting) return false;
    waiting_.push_back({{next_out_++, header, payload}});
    return true;
}

void SureLink::acknowledged(std::uint32_t up_to) {
    while (!waiting_.empty() && waiting_.front().item.number <= up_to) waiting_.pop_front();
}

std::vector<SureItem> SureLink::arrived(SureItem item) {
    std::vector<SureItem> ready;
    if (item.number < next_in_ || item.number >= next_in_ + 4 * window) return ready;   // had it, or nonsense
    early_.emplace(item.number, std::move(item));
    while (!early_.empty() && early_.begin()->first == next_in_) {
        ready.push_back(std::move(early_.begin()->second));
        early_.erase(early_.begin());
        ++next_in_;
    }
    return ready;
}

std::vector<std::uint8_t> encode_sure(std::uint32_t link, const SureItem& item) {
    Writer w;
    w.u32(link); w.u32(item.number);
    w.u8(static_cast<std::uint8_t>(item.header.type)); w.u8(item.header.from); w.u8(item.header.to);
    w.bytes.insert(w.bytes.end(), item.payload.begin(), item.payload.end());
    return std::move(w.bytes);
}

bool decode_sure(const std::vector<std::uint8_t>& payload, std::uint32_t& link, SureItem& item) {
    constexpr std::size_t before = 11;
    Reader r(payload.data(), payload.size());
    link = r.u32(); item.number = r.u32();
    const auto type = r.u8();
    item.header.from = r.u8(); item.header.to = r.u8();
    if (!r.ok() || !sure(static_cast<Msg>(type))) return false;
    item.header.type = static_cast<Msg>(type);
    item.payload.assign(payload.begin() + static_cast<std::ptrdiff_t>(before), payload.end());
    return true;
}

}
