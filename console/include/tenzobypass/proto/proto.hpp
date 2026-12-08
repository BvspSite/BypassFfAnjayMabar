#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <map>
#include <variant>
#include <sstream>

namespace tenzobypass {

inline std::vector<uint8_t> EnC_Vr(uint64_t n) {
    std::vector<uint8_t> h;
    while (true) {
        uint8_t besto = n & 0x7F;
        n >>= 7;
        if (n) besto |= 0x80;
        h.push_back(besto);
        if (!n) break;
    }
    return h;
}

inline uint64_t decode_varint(const uint8_t*& ptr, const uint8_t* end) {
    uint64_t res = 0;
    int shift = 0;
    while (ptr < end) {
        uint8_t b = *ptr++;
        res |= static_cast<uint64_t>(b & 0x7F) << shift;
        shift += 7;
        if (!(b & 0x80)) break;
    }
    return res;
}

inline std::vector<uint8_t> CrEaTe_VarianT(int field_num, uint64_t val) {
    auto tag = EnC_Vr((static_cast<uint64_t>(field_num) << 3) | 0);
    auto data = EnC_Vr(val);
    tag.insert(tag.end(), data.begin(), data.end());
    return tag;
}

inline std::vector<uint8_t> CrEaTe_LenGTh(int field_num, const std::vector<uint8_t>& val) {
    auto tag = EnC_Vr((static_cast<uint64_t>(field_num) << 3) | 2);
    auto len = EnC_Vr(val.size());
    tag.insert(tag.end(), len.begin(), len.end());
    tag.insert(tag.end(), val.begin(), val.end());
    return tag;
}

inline std::vector<uint8_t> CrEaTe_LenGTh(int field_num, const std::string& val) {
    std::vector<uint8_t> bytes(val.begin(), val.end());
    return CrEaTe_LenGTh(field_num, bytes);
}

struct ProtoField {
    int field_num = 0;
    int wire_type = 0;
    uint64_t varint_val = 0;
    std::vector<uint8_t> bytes_val;
    uint32_t fixed32_val = 0;
    uint64_t fixed64_val = 0;
};

struct ProtoMessage {
    std::vector<ProtoField> fields;

    bool parse(const uint8_t* data, size_t size) {
        fields.clear();
        const uint8_t* ptr = data;
        const uint8_t* end = data + size;

        while (ptr < end) {
            uint64_t key = decode_varint(ptr, end);
            int field_num = static_cast<int>(key >> 3);
            int wire_type = static_cast<int>(key & 0x07);

            ProtoField f;
            f.field_num = field_num;
            f.wire_type = wire_type;

            if (wire_type == 0) {
                f.varint_val = decode_varint(ptr, end);
            } else if (wire_type == 2) {
                uint64_t len = decode_varint(ptr, end);
                if (ptr + len > end) return false;
                f.bytes_val.assign(ptr, ptr + len);
                ptr += len;
            } else if (wire_type == 1) {
                if (ptr + 8 > end) return false;
                uint64_t v = 0;
                for (int i = 0; i < 8; ++i) v |= static_cast<uint64_t>(*ptr++) << (i * 8);
                f.fixed64_val = v;
            } else if (wire_type == 5) {
                if (ptr + 4 > end) return false;
                uint32_t v = 0;
                for (int i = 0; i < 4; ++i) v |= static_cast<uint32_t>(*ptr++) << (i * 8);
                f.fixed32_val = v;
            } else {
                return false;
            }
            fields.push_back(std::move(f));
        }
        return true;
    }

    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> out;
        for (const auto& f : fields) {
            if (f.wire_type == 0) {
                auto tag = EnC_Vr((static_cast<uint64_t>(f.field_num) << 3) | 0);
                auto val = EnC_Vr(f.varint_val);
                out.insert(out.end(), tag.begin(), tag.end());
                out.insert(out.end(), val.begin(), val.end());
            } else if (f.wire_type == 2) {
                auto tag = EnC_Vr((static_cast<uint64_t>(f.field_num) << 3) | 2);
                auto len = EnC_Vr(f.bytes_val.size());
                out.insert(out.end(), tag.begin(), tag.end());
                out.insert(out.end(), len.begin(), len.end());
                out.insert(out.end(), f.bytes_val.begin(), f.bytes_val.end());
            } else if (f.wire_type == 1) {
                auto tag = EnC_Vr((static_cast<uint64_t>(f.field_num) << 3) | 1);
                out.insert(out.end(), tag.begin(), tag.end());
                for (int i = 0; i < 8; ++i) out.push_back(static_cast<uint8_t>((f.fixed64_val >> (i * 8)) & 0xFF));
            } else if (f.wire_type == 5) {
                auto tag = EnC_Vr((static_cast<uint64_t>(f.field_num) << 3) | 5);
                out.insert(out.end(), tag.begin(), tag.end());
                for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>((f.fixed32_val >> (i * 8)) & 0xFF));
            }
        }
        return out;
    }

    bool has_field(int num) const {
        for (const auto& f : fields) {
            if (f.field_num == num) return true;
        }
        return false;
    }

    uint64_t get_varint(int num, uint64_t def = 0) const {
        for (const auto& f : fields) {
            if (f.field_num == num && f.wire_type == 0) return f.varint_val;
        }
        return def;
    }

    std::string get_string(int num, const std::string& def = "") const {
        for (const auto& f : fields) {
            if (f.field_num == num && f.wire_type == 2) {
                return std::string(f.bytes_val.begin(), f.bytes_val.end());
            }
        }
        return def;
    }

    void set_varint(int num, uint64_t val) {
        for (auto& f : fields) {
            if (f.field_num == num) {
                f.wire_type = 0;
                f.varint_val = val;
                return;
            }
        }
        ProtoField f;
        f.field_num = num;
        f.wire_type = 0;
        f.varint_val = val;
        fields.push_back(f);
    }

    void set_string(int num, const std::string& str) {
        std::vector<uint8_t> b(str.begin(), str.end());
        set_bytes(num, b);
    }

    void set_bytes(int num, const std::vector<uint8_t>& b) {
        for (auto& f : fields) {
            if (f.field_num == num) {
                f.wire_type = 2;
                f.bytes_val = b;
                return;
            }
        }
        ProtoField f;
        f.field_num = num;
        f.wire_type = 2;
        f.bytes_val = b;
        fields.push_back(f);
    }
};

}

