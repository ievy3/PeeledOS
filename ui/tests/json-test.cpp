// The JSON reader (src/json.cpp): a name given twice keeps the last value in the first one's place, in small objects
// and in large ones, and a large object of distinct names is read in time (Bshare reads what anyone on the Wi-Fi
// sends it; a scan of every earlier name for each new one took 17 s of CPU for 100,000 names). tests/run.sh runs it
#include "json.h"
#include <chrono>
#include <cstdio>
#include <string>

using namespace banana;

static int fails = 0;
static void same(const char* what, const std::string& got, const std::string& want)
{
	if (got != want) { fprintf(stderr, "FAIL %s: \"%s\", wanted \"%s\"\n", what, got.c_str(), want.c_str()); fails++; }
}
static std::string names(const JVal& v)
{
	std::string s;
	for (auto& e : v.obj) s += e.first + "=" + std::to_string((int)e.second->n) + " ";
	return s;
}

int main()
{
	JPtr small = parseJson("{\"a\":1,\"b\":2,\"a\":3}");
	same("a small object's name given twice", small ? names(*small) : "(not read)", "a=3 b=2 ");

	std::string text = "{";
	for (int i = 0; i < 40; i++) text += "\"k" + std::to_string(i) + "\":" + std::to_string(i) + ",";
	text += "\"k3\":100,\"k30\":300,\"k40\":40}";
	JPtr large = parseJson(text);
	std::string want;
	for (int i = 0; i < 40; i++) want += "k" + std::to_string(i) + "=" + std::to_string(i == 3 ? 100 : i == 30 ? 300 : i) + " ";
	want += "k40=40 ";
	same("a large object's names given twice", large ? names(*large) : "(not read)", want);
	same("get() finds the last value", large && large->get("k30") ? std::to_string((int)large->get("k30")->n) : "", "300");

	std::string big = "{\"files\":{";
	for (int i = 0; i < 100000; i++) big += (i ? ",\"k" : "\"k") + std::to_string(i) + "\":0";
	big += "}}";
	auto t0 = std::chrono::steady_clock::now();
	JPtr j = parseJson(big);
	double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	same("100,000 names read", j && j->get("files") ? std::to_string(j->get("files")->obj.size()) : "", "100000");
	if (s > 3) { fprintf(stderr, "FAIL 100,000 names took %.1f s\n", s); fails++; }

	if (fails) return 1;
	fprintf(stderr, "json-test: ok (100,000 names in %.2f s)\n", s);
	return 0;
}
