#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

class FastFuzzySearch {
private:
    struct Entry {
        std::string word;
        uint64_t histogram;
    };

    std::vector<Entry> dictionary;

    // Build a 64-bit histogram with 16 buckets of 4 bits.
    static uint64_t makeHistogram(std::string_view s) {
        uint64_t histogram = 0;

        for (unsigned char c : s) {
            unsigned bucket = c & 0x0F;
            unsigned shift = bucket * 4;

            uint64_t count = (histogram >> shift) & 0x0F;

            // Saturate at 15 to avoid overflowing into
            // the neighboring bucket.
            if (count < 15) {
                histogram += uint64_t{1} << shift;
            }
        }

        return histogram;
    }

    // Calculate a lower bound on Levenshtein distance.
    //
    // Each insertion/deletion changes one histogram count.
    // Each substitution changes at most two counts.
    //
    // Therefore:
    //
    // lower_bound = ceil(sum(abs(countA - countB)) / 2)
    //
    // This is valid when bucket counts are exact.
    static int histogramLowerBound(
        uint64_t a,
        uint64_t b
    ) {
        int difference = 0;

        for (int i = 0; i < 16; ++i) {
            int countA = (a >> (i * 4)) & 0x0F;
            int countB = (b >> (i * 4)) & 0x0F;

            difference += std::abs(countA - countB);
        }

        return (difference + 1) / 2;
    }

    // Threshold-limited Levenshtein distance.
    // Returns maxDistance + 1 when the distance exceeds
    // the threshold.
    static int levenshtein(
        std::string_view a,
        std::string_view b,
        int maxDistance
    ) {
        if (a.size() > b.size()) {
            std::swap(a, b);
        }

        const int m = static_cast<int>(a.size());
        const int n = static_cast<int>(b.size());

        if (n - m > maxDistance) {
            return maxDistance + 1;
        }

        std::vector<int> previous(m + 1);
        std::vector<int> current(m + 1);

        for (int j = 0; j <= m; ++j) {
            previous[j] = j;
        }

        for (int i = 1; i <= n; ++i) {
            current[0] = i;
            int rowMin = current[0];

            for (int j = 1; j <= m; ++j) {
                int cost = (a[j - 1] == b[i - 1]) ? 0 : 1;

                current[j] = std::min({
                    previous[j] + 1,
                    current[j - 1] + 1,
                    previous[j - 1] + cost
                });

                rowMin = std::min(rowMin, current[j]);
            }

            if (rowMin > maxDistance) {
                return maxDistance + 1;
            }

            std::swap(previous, current);
        }

        return previous[m];
    }

public:
    void addWord(std::string word) {
        uint64_t histogram = makeHistogram(word);

        dictionary.push_back({
            std::move(word),
            histogram
        });
    }

    struct Match {
        std::string word;
        int distance;
    };

    std::vector<Match> search(
        std::string_view query,
        int maxDistance
    ) const {
        std::vector<Match> results;

        if (maxDistance < 0) {
            return results;
        }

        uint64_t queryHistogram = makeHistogram(query);

        for (const auto& entry : dictionary) {

            // Filter 1: Length difference
            int lengthDifference = static_cast<int>(
                std::abs(
                    static_cast<long long>(entry.word.size()) -
                    static_cast<long long>(query.size())
                )
            );

            if (lengthDifference > maxDistance) {
                continue;
            }

            // Filter 2: Histogram lower bound
            int lowerBound = histogramLowerBound(
                queryHistogram,
                entry.histogram
            );

            if (lowerBound > maxDistance) {
                continue;
            }

            // Filter 3: Actual Levenshtein distance
            int distance = levenshtein(
                query,
                entry.word,
                maxDistance
            );

            if (distance <= maxDistance) {
                results.push_back({
                    entry.word,
                    distance
                });
            }
        }

        std::sort(
            results.begin(),
            results.end(),
            [](const Match& a, const Match& b) {
                if (a.distance != b.distance) {
                    return a.distance < b.distance;
                }
                return a.word < b.word;
            }
        );

        return results;
    }
};

int main() {
    FastFuzzySearch searcher;

    searcher.addWord("hello");
    searcher.addWord("hallo");
    searcher.addWord("help");
    searcher.addWord("world");
    searcher.addWord("hell");
    searcher.addWord("yellow");
    searcher.addWord("hero");

    std::string query = "helo";
    int maxDistance = 2;

    auto results = searcher.search(query, maxDistance);

    std::cout << "Matches for \"" << query << "\":\n";

    for (const auto& match : results) {
        std::cout
            << match.word
            << " (distance: "
            << match.distance
            << ")\n";
    }

    return 0;
}
