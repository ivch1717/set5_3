#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <unordered_set>

class hyperloglog {
private:
    std::string alphabet = "abcdefghijklmnopqrstuvwxyz"
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "0123456789"
            "-";
    std::mt19937_64 rng;
    std::size_t N;
public:
    hyperloglog(std::size_t N, uint64_t seed = 1e9+7) : N(N), rng(seed) {}

    std::string generate(std::size_t len) {
        std::string s;
        s.reserve(len);
        for (std::size_t i = 0; i < len; i++) {
            s.push_back(alphabet[rng() % alphabet.size()]);
        }
        return s;
    }

    std::vector<std::string> gen_all() {
        std::vector<std::string> v(N);
        for (int i = 0; i < N; i++) {
            v[i] = generate(25 + rng() % 6);
        }
        return v;
    }

    std::vector<std::vector<std::string>> gen_part(int base = 5) {
        int j = 0, cnt = 0;
        std::vector<std::vector<std::string>> ans;
        ans.emplace_back();
        for (int i = 0; i < N; i++) {
            if (cnt * 100 >= base * N) {
                cnt = 0;
                ans.emplace_back();
                j++;
            }
            ans[j].push_back(generate(25 + rng() % 6));
            cnt++;
        }
        return ans;
    }
};

class HashFuncGen {
public:
    uint32_t operator()(const std::string& s) const {
        uint32_t h = 2166136261u;
        for (unsigned char c : s) {
            h ^= static_cast<uint32_t>(c);
            h *= 16777619u;
        }
        return h;
    }
};

void test_uniformity() {
    const std::size_t N = 2000000;
    const std::size_t B = 1024;

    hyperloglog gen(N, 42);
    HashFuncGen h;

    auto data = gen.gen_all();

    std::vector<std::size_t> bucket(B, 0);

    for (auto &s : data) {
        uint32_t hv = h(s);
        bucket[hv % B]++;
    }

    double avg = static_cast<double>(N) / B;

    std::size_t mn = N, mx = 0;
    long long sum = 0;

    for (auto x : bucket) {
        mn = std::min(mn, x);
        mx = std::max(mx, x);
        sum += x;
    }

    double var = 0.0;
    for (auto x : bucket) {
        double d = x - avg;
        var += d * d;
    }
    var /= B;
    double stddev = std::sqrt(var);

    double cv = stddev / avg;

    double chi2 = 0.0;
    for (auto x : bucket) {
        double d = x - avg;
        chi2 += d * d / avg;
    }

    std::cout << "==== Hash uniformity test ====\n";
    std::cout << "Buckets: " << B << "\n";
    std::cout << "Total hashes: " << N << "\n";
    std::cout << "Expected per bucket: " << avg << "\n\n";

    std::cout << "Min: " << mn << " (" << mn / avg << " * avg)\n";
    std::cout << "Max: " << mx << " (" << mx / avg << " * avg)\n\n";

    std::cout << "Variance: " << var << "\n";
    std::cout << "Std deviation: " << stddev << "\n";
    std::cout << "Coeff of variation (std/avg): " << cv << "\n\n";

    std::cout << "Chi-square statistic: " << chi2
              << "  (df = " << (B - 1) << ")\n";
}


class HyperLogLog {
private:
    int B;
    HashFuncGen h;
    std::vector<int> rank;
    double aq;

    uint32_t get_index(uint32_t hv) const {
        return hv >> (32 - B);
    }

    int first_one(uint32_t hv) const {
        uint32_t w = hv << B;

        if (w == 0) return 32 - B + 1;

        return __builtin_clz(w) + 1;
    }

public:
    HyperLogLog(int B) : B(B) {
        h = HashFuncGen();
        rank.assign(1 << B, 0);
        aq = 0.7213 / (1.0 + 1.079 / (1 << B));
    }

    void add(const std::string& s) {
        uint32_t hv = h(s);
        size_t ind = get_index(hv);
        rank[ind] = std::max(rank[ind], first_one(hv));
    }

    double estimate() const {
        double z = 0;
        for (auto i : rank) {
            z += std::pow(2.0, -i);
        }
        return aq * rank.size() * rank.size() / z;
    }
};


void test_hyperloglog() {
    const int STREAMS = 10;
    const std::size_t N = 10000000;
    const int base = 5;
    const int B = 12;

    std::ofstream out("results.txt");

    for (int s = 0; s < STREAMS; ++s) {
        hyperloglog gen(N, 42 + s);
        auto parts = gen.gen_part(base);

        HyperLogLog hll(B);
        std::unordered_set<std::string> exact;
        exact.reserve(N);

        for (std::size_t part = 0; part < parts.size(); ++part) {
            for (const auto& x : parts[part]) {
                hll.add(x);
                exact.insert(x);
            }

            out << (s + 1)
                << " " << exact.size()
                << " " << hll.estimate()
                << "\n";
        }
    }

    out.close();
}


int main() {
    test_uniformity();
    return 0;
}