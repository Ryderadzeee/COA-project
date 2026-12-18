#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

class BranchPredictor {
public:
    virtual ~BranchPredictor() = default;
    virtual bool predict(uint64_t pc) const = 0;
    virtual void update(uint64_t pc, bool taken) = 0;
    virtual std::string name() const = 0;
    virtual std::size_t table_size() const = 0;
};

class StaticPredictor final : public BranchPredictor {
public:
    explicit StaticPredictor(bool always_taken) : always_taken_(always_taken) {}

    bool predict(uint64_t) const override { return always_taken_; }
    void update(uint64_t, bool) override {}
    std::string name() const override {
        return always_taken_ ? "Static-Taken" : "Static-NotTaken";
    }
    std::size_t table_size() const override { return 0; }

private:
    bool always_taken_;
};

class OneBitPredictor final : public BranchPredictor {
public:
    explicit OneBitPredictor(std::size_t size) : table_(size, 0), mask_(size - 1) {
        if (size == 0 || (size & (size - 1)) != 0) {
            throw std::invalid_argument("BHT size must be a power of 2");
        }
    }
    bool predict(uint64_t pc) const override {
        return table_[pc & mask_] == 1;
    }

    void update(uint64_t pc, bool taken) override {
        table_[pc & mask_] = taken ? 1 : 0;
    }

    std::string name() const override { return "1-Bit"; }
    std::size_t table_size() const override { return table_.size(); }

private:
    std::vector<uint8_t> table_;
    std::size_t mask_;
};

class TwoBitPredictor final : public BranchPredictor {
public:
    explicit TwoBitPredictor(std::size_t size) : table_(size, 1), mask_(size - 1) {
        if (size == 0 || (size & (size - 1)) != 0) {
            throw std::invalid_argument("BHT size must be a power of 2");
        }
    }

    bool predict(uint64_t pc) const override {
        return table_[pc & mask_] >= 2;
    }

    void update(uint64_t pc, bool taken) override {
        uint8_t& state = table_[pc & mask_];
        if (taken) {
            if (state < 3) ++state;
        } else {
            if (state > 0) --state;
        }
    }

    std::string name() const override { return "2-Bit"; }
    std::size_t table_size() const override { return table_.size(); }

private:
    std::vector<uint8_t> table_;
    std::size_t mask_;
};