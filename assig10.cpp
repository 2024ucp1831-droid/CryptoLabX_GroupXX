#include <iostream>
#include <iomanip>
#include <random>
#include <vector>
#include <string>
#include <cstdint>
#include <chrono>
#include <sstream>

using namespace std;

string to_hex(const vector<uint8_t>& data) {
    ostringstream oss;
    for (uint8_t b : data)
        oss << hex << setw(2) << setfill('0') << (int)b;
    return oss.str();
}

// Unified keystream XOR / generator using inbuilt MT19937 (8 bits per step)
vector<uint8_t> mt_xor(const vector<uint8_t>& data, uint32_t seed) {
    mt19937 rng(seed);
    vector<uint8_t> out(data.size());
    for (size_t i = 0; i < data.size(); ++i)
        out[i] = data[i] ^ (rng() & 0xFF);
    return out;
}

vector<uint8_t> gen_token(int64_t seed) {
    return mt_xor(vector<uint8_t>(16, 0), static_cast<uint32_t>(seed));
}

int main() {
    mt19937 sim(random_device{}());

    // ================= PART A: MT19937 STREAM CIPHER =================
    cout << "=== PART A: MT19937 STREAM CIPHER ===\n";

    // 1-2. Encrypt & decrypt verification
    string msg = "Cryptographic PRNGs must never be predictable!";
    vector<uint8_t> msg_b(msg.begin(), msg.end());
    auto enc = mt_xor(msg_b, 12345);
    auto dec = mt_xor(enc, 12345);
    string dec_str(dec.begin(), dec.end());

    cout << "Test Cipher (Hex) : " << to_hex(enc) << "\n"
         << "Decrypted         : " << dec_str << " [" << (msg == dec_str ? "PASS" : "FAIL") << "]\n\n";

    // 3. Random prefix (5-20 printable chars) + 14 'A's, 16-bit seed
    int len = uniform_int_distribution<int>(5, 20)(sim);
    uniform_int_distribution<int> ch(33, 126);
    string plain;
    for (int i = 0; i < len; ++i) plain += (char)ch(sim);
    plain += string(14, 'A');

    uint32_t secret_seed = uniform_int_distribution<uint32_t>(0, 65535)(sim);
    auto cipher = mt_xor(vector<uint8_t>(plain.begin(), plain.end()), secret_seed);

    cout << "Target Plaintext  : " << plain << "\n"
         << "Secret Seed       : " << secret_seed << "\n"
         << "Ciphertext (Hex)  : " << to_hex(cipher) << "\n\n";

    // 4-5. Brute-force 16-bit seed space
    string crib(14, 'A');
    for (uint32_t s = 0; s <= 65535; ++s) {
        auto cand_b = mt_xor(cipher, s);
        string cand(cand_b.begin(), cand_b.end());
        if (cand.find(crib) != string::npos) {
            cout << "Recovered Seed    : " << s << " (Tested " << s + 1 << " seeds)\n"
                 << "Recovered Text    : " << cand << "\n"
                 << "Verification      : " << (s == secret_seed && cand == plain ? "PASS" : "FAIL") << "\n\n";
            break;
        }
    }

    // ================= PART B: PREDICTABLE RESET TOKENS =================
    cout << "=== PART B: PREDICTABLE RESET TOKENS ===\n";

    // 6-8. Generate token seeded with current Unix timestamp T
    int64_t T = chrono::duration_cast<chrono::seconds>(
        chrono::system_clock::now().time_since_epoch()).count();
    auto token = gen_token(T);

    cout << "Timestamp (T)     : " << T << "\n"
         << "Token (Hex)       : " << to_hex(token) << "\n\n";

    // 9-11. Search interval [T_est - 300, T_est + 300]
    int64_t start = (T + 42) - 300, end = (T + 42) + 300;
    int tested = 0;

    for (int64_t cand_T = start; cand_T <= end; ++cand_T) {
        tested++;
        if (gen_token(cand_T) == token) {
            auto verified = gen_token(cand_T);
            cout << "Search Interval   : [" << start << ", " << end << "]\n"
                 << "Candidates Tested : " << tested << "\n"
                 << "Recovered T       : " << cand_T << "\n"
                 << "Verified Token    : " << to_hex(verified) 
                 << " [" << (verified == token && cand_T == T ? "PASS" : "FAIL") << "]\n";
            break;
        }
    }
    return 0;
}