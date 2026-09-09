#include "pch.h"

#if UNKNOWNCHEATS == 0
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")

namespace
{
    using namespace Hacks::ProfileCheck;

    constexpr int kMaxPlayers = 64;
    constexpr uint64_t kMinSteamId64 = 0x0110000100000000ULL;
    constexpr size_t kMaxResponseBytes = 4u << 20;
    constexpr auto kAutoScanInterval = std::chrono::seconds(3);
    constexpr auto kNotifyDuration = std::chrono::seconds(15);

    const ImVec4 kAccent = ImVec4(0.45f, 0.55f, 1.00f, 1.00f);

    std::mutex g_mutex;
    std::map<uint64_t, Entry> g_entries;
    std::vector<uint64_t> g_lobby;
    std::deque<uint64_t> g_queue;
    std::condition_variable g_cv;
    std::atomic<bool> g_workerStarted{ false };
    std::atomic<int> g_inFlight{ 0 };
    std::vector<std::string> g_notifyNames;
    std::chrono::steady_clock::time_point g_notifyUntil{};
    std::chrono::steady_clock::time_point g_lastAutoScan{};

    std::string Format(const char* fmt, ...)
    {
        char buf[192];
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
        return buf;
    }

    std::string Join(const std::vector<std::string>& parts, const char* separator)
    {
        std::string out;
        for (const std::string& part : parts)
        {
            if (!out.empty())
                out += separator;
            out += part;
        }
        return out;
    }

    class Handle
    {
      public:
        explicit Handle(HINTERNET h = nullptr) : h_(h) {}
        ~Handle()
        {
            if (h_)
                WinHttpCloseHandle(h_);
        }

        Handle(const Handle&) = delete;
        Handle& operator=(const Handle&) = delete;

        operator HINTERNET() const
        {
            return h_;
        }
        explicit operator bool() const
        {
            return h_ != nullptr;
        }

      private:
        HINTERNET h_;
    };

    std::string HttpGet(HINTERNET session, const wchar_t* host, const std::wstring& path,
                        const std::wstring& referer, DWORD& status)
    {
        status = 0;

        if (!session)
            return {};

        Handle connect(WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0));
        if (!connect)
            return {};

        Handle request(WinHttpOpenRequest(connect, L"GET", path.c_str(), nullptr,
                                          WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                          WINHTTP_FLAG_SECURE));
        if (!request)
            return {};

        const std::wstring headers =
            referer.empty() ? std::wstring() : L"Referer: " + referer + L"\r\n";

        if (!WinHttpSendRequest(
                request, headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(),
                headers.empty() ? 0 : static_cast<DWORD>(-1), WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
            return {};

        if (!WinHttpReceiveResponse(request, nullptr))
            return {};

        DWORD statusSize = sizeof(status);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                                 WINHTTP_NO_HEADER_INDEX))
            status = 0;

        if (status != 200)
            return {};

        std::string body;
        for (;;)
        {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available) || available == 0)
                break;

            const size_t offset = body.size();
            body.resize(offset + available);

            DWORD read = 0;
            if (!WinHttpReadData(request, body.data() + offset, available, &read))
            {
                body.resize(offset);
                break;
            }
            body.resize(offset + read);

            if (body.size() > kMaxResponseBytes)
                break;
        }

        return body;
    }

    using Cursor = std::string::const_iterator;

    std::optional<float> SearchFloat(Cursor first, Cursor last, const std::string& pattern)
    {
        try
        {
            const std::regex re(pattern);
            std::match_results<Cursor> m;
            if (std::regex_search(first, last, m, re) && m.size() > 1)
                return std::stof(m[1].str());
        }
        catch (...)
        {
        }
        return std::nullopt;
    }

    std::optional<float> SearchFloat(const std::string& text, const std::string& pattern)
    {
        return SearchFloat(text.begin(), text.end(), pattern);
    }

    std::optional<float> SearchAfter(const std::string& html, const std::string& needle,
                                     size_t skip, size_t window, const std::string& pattern)
    {
        const size_t found = html.find(needle);
        if (found == std::string::npos)
            return std::nullopt;

        const size_t start = found + skip;
        size_t end = start + window;
        if (end > html.size())
            end = html.size();

        return SearchFloat(html.begin() + start, html.begin() + end, pattern);
    }

    std::optional<float> LeetifyValue(const std::string& html, const std::string& label,
                                      const std::string& suffix)
    {
        return SearchAfter(html, label, 0, 800, R"(>\s*([0-9]+(?:\.[0-9]+)?)\s*</span>)" + suffix);
    }

    std::optional<float> CsstatValue(const std::string& html, const std::string& label)
    {
        const std::string needle = "uppercase\">" + label;
        return SearchAfter(html, needle, needle.size(), 300,
                           R"(>\s*([0-9]+(?:\.[0-9]+)?)\s*%?\s*<)");
    }

    struct Stats
    {
        std::optional<float> preaim;
        std::optional<float> ttd;
        std::optional<float> matches;

        std::optional<float> kd;
        std::optional<float> adr;
        std::optional<float> headshots;
        std::optional<float> rating;
        std::optional<float> csMatches;

        std::optional<float> bannedGames;

        bool HasAimData() const
        {
            return preaim.has_value() || ttd.has_value();
        }
        bool HasCsstats() const
        {
            return kd.has_value() && adr.has_value();
        }
    };

    Stats ParseFragments(const std::string& leetify, const std::string& csstats)
    {
        Stats s;

        s.preaim = LeetifyValue(leetify, "Preaim", "");
        s.ttd = LeetifyValue(leetify, "Time to DMG", "ms");
        s.matches = SearchFloat(leetify, R"(Matches[\s\S]{0,240}?>\s*([0-9]+)\s*<)");

        s.kd = CsstatValue(csstats, "KD");
        s.adr = CsstatValue(csstats, "ADR");
        s.headshots = CsstatValue(csstats, "HS%");
        s.rating = CsstatValue(csstats, "Rating");
        s.csMatches = CsstatValue(csstats, "Matches");

        s.bannedGames =
            SearchFloat(csstats, R"(With banned players[\s\S]{0,160}?([0-9]+(?:\.[0-9]+)?)%)");

        if (s.preaim && (*s.preaim <= 0.0f || *s.preaim >= 180.0f))
            s.preaim.reset();
        if (s.ttd && (*s.ttd <= 0.0f || *s.ttd >= 5000.0f))
            s.ttd.reset();

        return s;
    }

    struct Report
    {
        float score = 0.0f;
        std::string reasons;

        void Add(float weight, const std::string& line)
        {
            score += weight;
            if (!reasons.empty())
                reasons += '\n';
            reasons += line;
        }
    };

    Risk RiskFromScore(float score)
    {
        if (score >= 0.75f)
            return Risk::LikelyCheat;
        if (score >= 0.45f)
            return Risk::Suspect;
        if (score >= 0.20f)
            return Risk::Watch;
        return Risk::Clean;
    }

    std::string BuildSummary(const Stats& s)
    {
        std::vector<std::string> parts;

        if (s.preaim)
            parts.push_back(Format("preaim %.1f deg", *s.preaim));
        if (s.ttd)
            parts.push_back(Format("TTD %.0fms", *s.ttd));
        if (s.HasCsstats())
            parts.push_back(Format("KD %.2f  HS %.0f%%  rating %.2f", *s.kd,
                                   s.headshots.value_or(0.0f), s.rating.value_or(0.0f)));
        if (s.bannedGames && *s.bannedGames > 0.0f)
            parts.push_back(Format("banned lobbies %.1f%%", *s.bannedGames));
        if (!s.HasAimData() && s.HasCsstats())
            parts.push_back("no Leetify aim data");

        return Join(parts, "  |  ");
    }

    void Score(const Stats& s, Entry& e)
    {
        Report report;

        if (s.ttd)
        {
            if (*s.ttd < 150.0f)
                report.Add(0.50f,
                           Format("Time-to-damage %.0f ms - below human reaction time", *s.ttd));
            else if (*s.ttd < 250.0f)
                report.Add(
                    0.30f,
                    Format("Time-to-damage %.0f ms - faster than any pro (device: 322)", *s.ttd));
        }

        if (s.preaim)
        {
            if (*s.preaim < 1.5f)
                report.Add(0.40f,
                           Format("Preaim %.2f deg - crosshair already on targets", *s.preaim));
            else if (*s.preaim < 3.0f)
                report.Add(0.15f,
                           Format("Preaim %.2f deg - tighter than pros (device: 5.4)", *s.preaim));
        }

        if (s.HasCsstats())
        {
            const float headshots = s.headshots.value_or(0.0f);
            const float rating = s.rating.value_or(0.0f);

            if (headshots > 75.0f)
                report.Add(0.30f,
                           Format("Headshot rate %.0f%% - far above pros (~52%%)", headshots));
            else if (headshots > 65.0f && rating > 1.30f)
                report.Add(0.20f, Format("Headshot rate %.0f%% at rating %.2f", headshots, rating));
        }

        if (s.bannedGames)
        {
            if (*s.bannedGames > 15.0f)
                report.Add(0.30f, Format("%.1f%% of matches had a banned player", *s.bannedGames));
            else if (*s.bannedGames > 8.0f)
                report.Add(0.15f, Format("%.1f%% of matches had a banned player", *s.bannedGames));
        }

        if (!s.HasAimData() && !s.HasCsstats())
        {
            e.risk = Risk::NoData;
            e.score = 0.0f;
            e.reasons = "Not tracked on Leetify or csstats.gg - nothing to measure. "
                        "This is neither a good nor a bad sign.";
        }
        else
        {
            e.score = std::clamp(report.score, 0.0f, 1.0f);
            e.reasons = report.reasons;
            e.risk = RiskFromScore(e.score);
        }

        e.summary = BuildSummary(s);
    }

    struct InFlightGuard
    {
        InFlightGuard()
        {
            g_inFlight.fetch_add(1);
        }
        ~InFlightGuard()
        {
            g_inFlight.fetch_sub(1);
        }
    };

    Entry Fetch(HINTERNET session, uint64_t id)
    {
        const std::wstring sid = std::to_wstring(id);
        const std::wstring referer = L"https://csst.at/profile/" + sid;

        DWORD statusLeetify = 0;
        DWORD statusCsstats = 0;
        const std::string leetify =
            HttpGet(session, L"csst.at", L"/" + sid + L"/leetify", referer, statusLeetify);
        const std::string csstats =
            HttpGet(session, L"csst.at", L"/" + sid + L"/csstatsgg", referer, statusCsstats);

        Entry result;
        if (leetify.empty() && csstats.empty())
        {
            result.risk = Risk::NoData;
            result.reasons = "Could not reach csst.at (offline or rate-limited).";
        }
        else
        {
            Score(ParseFragments(leetify, csstats), result);
        }

        return result;
    }

    void Publish(uint64_t id, Entry&& result)
    {
        std::lock_guard<std::mutex> lock(g_mutex);

        auto it = g_entries.find(id);
        if (it == g_entries.end())
            return;

        Entry& entry = it->second;
        entry.risk = result.risk;
        entry.score = result.score;
        entry.reasons = std::move(result.reasons);
        entry.summary = std::move(result.summary);

        const bool flagged = entry.risk == Risk::Suspect || entry.risk == Risk::LikelyCheat;
        if (!flagged || !Settings::notify)
            return;

        g_notifyNames.push_back(entry.name.empty() ? std::to_string(entry.steamId) : entry.name);
        g_notifyUntil = std::chrono::steady_clock::now() + kNotifyDuration;
    }

    void WorkerLoop()
    {
        Handle session(WinHttpOpen(L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                   L"(KHTML, like Gecko) Chrome/124.0 Safari/537.36",
                                   WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0));

        if (session)
            WinHttpSetTimeouts(session, 5000, 5000, 10000, 10000);

        for (;;)
        {
            uint64_t id = 0;
            {
                std::unique_lock<std::mutex> lock(g_mutex);
                g_cv.wait(lock, []
                          { return !g_queue.empty(); });
                id = g_queue.front();
                g_queue.pop_front();
            }

            InFlightGuard guard;
            Publish(id, Fetch(session, id));
        }
    }

    void EnsureWorker()
    {
        bool expected = false;
        if (g_workerStarted.compare_exchange_strong(expected, true))
            std::thread(WorkerLoop).detach();
    }

    struct RawPlayer
    {
        uint64_t steamId;
        char name[128];
    };

    int CollectLobby(RawPlayer* out, int maxOut)
    {
        int count = 0;

        __try
        {
            for (int i = 1; i <= kMaxPlayers && count < maxOut; i++)
            {
                uintptr_t controller = GetBaseEntity(i);
                if (!controller)
                    continue;

                uint64_t steamId = *reinterpret_cast<uint64_t*>(
                    controller + cs2_dumper::schemas::client_dll::CBasePlayerController::m_steamID);
                if (steamId < kMinSteamId64)
                    continue;

                out[count].steamId = steamId;
                out[count].name[0] = '\0';

                char* namePtr = *reinterpret_cast<char**>(
                    controller +
                    cs2_dumper::schemas::client_dll::CCSPlayerController::m_sSanitizedPlayerName);
                if (namePtr)
                {
                    int n = 0;
                    while (n < 127 && namePtr[n] != '\0')
                    {
                        out[count].name[n] = namePtr[n];
                        n++;
                    }
                    out[count].name[n] = '\0';
                }

                count++;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }

        return count;
    }

    ImVec4 RiskColor(Risk r)
    {
        switch (r)
        {
        case Risk::Clean:
            return ImVec4(0.35f, 0.85f, 0.45f, 1.0f);
        case Risk::Watch:
            return ImVec4(0.95f, 0.80f, 0.25f, 1.0f);
        case Risk::Suspect:
            return ImVec4(1.00f, 0.55f, 0.20f, 1.0f);
        case Risk::LikelyCheat:
            return ImVec4(1.00f, 0.30f, 0.30f, 1.0f);
        case Risk::NoData:
            return ImVec4(0.55f, 0.57f, 0.62f, 1.0f);
        default:
            return ImVec4(0.60f, 0.62f, 0.68f, 1.0f);
        }
    }

    const char* RiskLabel(Risk r)
    {
        switch (r)
        {
        case Risk::Clean:
            return "CLEAN";
        case Risk::Watch:
            return "WATCH";
        case Risk::Suspect:
            return "SUSPECT";
        case Risk::LikelyCheat:
            return "LIKELY CHEAT";
        case Risk::NoData:
            return "NO DATA";
        default:
            return "...";
        }
    }

    void SectionHeader(const char* icon, const char* label)
    {
        ImGui::PushFont(fonts::Header);
        ImGui::TextColored(kAccent, "%s  %s", icon, label);
        ImGui::PopFont();
        ImGui::Separator();
    }

    std::vector<Entry> SnapshotLobby()
    {
        std::vector<Entry> rows;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            rows.reserve(g_lobby.size());
            for (uint64_t id : g_lobby)
            {
                auto it = g_entries.find(id);
                if (it != g_entries.end())
                    rows.push_back(it->second);
            }
        }

        std::sort(rows.begin(), rows.end(),
                  [](const Entry& a, const Entry& b)
                  {
                      if (a.score != b.score)
                          return a.score > b.score;
                      return a.name < b.name;
                  });

        return rows;
    }

    void DrawSettings()
    {
        SectionHeader(ICON_PH_DETECTIVE, "Lobby Check");

        if (ImGui::Checkbox("Enabled", &Settings::enabled))
            config::save();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Looks players up on csst.at (Leetify + csstats.gg)");

        if (ImGui::Checkbox("Auto-scan lobby", &Settings::autoscan))
            config::save();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Checks everyone automatically a few seconds after they join");

        if (ImGui::Checkbox("Notify on detection", &Settings::notify))
            config::save();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Shows an on-screen warning even while this menu is closed");

        ImGui::Dummy(ImVec2(0.0f, 4.0f));

        const bool inMatch = IsInMatch();
        if (!inMatch)
        {
            ImGui::TextColored(ImVec4(0.95f, 0.75f, 0.25f, 1.0f),
                               "Not in a match - join a game to scan.");
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        }

        if (ImGui::Button(ICON_PH_MAGNIFYING_GLASS "  Scan now", ImVec2(150.0f, 0.0f)) && inMatch)
            ScanLobby(true);

        if (!inMatch)
            ImGui::PopStyleVar();

        ImGui::SameLine();
        const int pending = g_inFlight.load();
        if (pending > 0)
            ImGui::TextDisabled("checking %d...", pending);
    }

    void DrawPlayerRow(const Entry& e)
    {
        ImGui::PushID(static_cast<int>(e.steamId & 0x7FFFFFFF));

        ImGui::TextColored(RiskColor(e.risk), "%-13s", RiskLabel(e.risk));
        ImGui::SameLine(130.0f);
        ImGui::TextUnformatted(e.name.empty() ? "(unknown)" : e.name.c_str());

        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            ImGui::Text("SteamID: %llu", static_cast<unsigned long long>(e.steamId));
            if (!e.summary.empty())
                ImGui::TextUnformatted(e.summary.c_str());
            if (!e.reasons.empty())
            {
                ImGui::Separator();
                ImGui::TextUnformatted(e.reasons.c_str());
            }
            ImGui::Separator();
            ImGui::TextDisabled("Click to open the full profile on csst.at");
            ImGui::EndTooltip();
        }

        if (ImGui::IsItemClicked())
        {
            const std::string url =
                Format("https://csst.at/profile/%llu", static_cast<unsigned long long>(e.steamId));
            ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }

        if (!e.summary.empty())
        {
            ImGui::SameLine(130.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);
            ImGui::TextDisabled("%s", e.summary.c_str());
        }

        ImGui::PopID();
    }
}

void Hacks::ProfileCheck::Settings::Save(std::ofstream& out)
{
    out << enabled << '\n';
    out << autoscan << '\n';
    out << notify << '\n';
}

void Hacks::ProfileCheck::Settings::Load(std::ifstream& in)
{
    if (!(in >> enabled >> autoscan >> notify))
    {
        enabled = false;
        autoscan = true;
        notify = true;
    }
}

void Hacks::ProfileCheck::ScanLobby(bool force)
{
    if (!IsInMatch())
        return;

    RawPlayer players[kMaxPlayers];
    const int count = CollectLobby(players, kMaxPlayers);
    if (count == 0)
        return;

    EnsureWorker();

    bool queued = false;
    {
        std::lock_guard<std::mutex> lock(g_mutex);

        g_lobby.clear();
        for (int i = 0; i < count; i++)
        {
            const uint64_t id = players[i].steamId;
            const char* name = players[i].name;
            g_lobby.push_back(id);

            auto it = g_entries.find(id);
            const bool known = it != g_entries.end();
            if (known)
            {
                if (name[0] != '\0')
                    it->second.name = name;

                if (!force)
                    continue;
            }

            Entry& e = g_entries[id];
            e.steamId = id;
            if (name[0] != '\0')
                e.name = name;
            e.risk = Risk::Pending;
            e.score = 0.0f;
            e.reasons.clear();
            e.summary.clear();

            g_queue.push_back(id);
            queued = true;
        }
    }

    if (queued)
        g_cv.notify_all();
}

void Hacks::ProfileCheck::Update()
{
    if (!Settings::enabled || !Settings::autoscan || !IsInMatch())
        return;

    const auto now = std::chrono::steady_clock::now();
    if (now - g_lastAutoScan < kAutoScanInterval)
        return;

    g_lastAutoScan = now;
    ScanLobby(false);
}

bool Hacks::ProfileCheck::HasActiveNotification()
{
    if (!Settings::enabled || !Settings::notify)
        return false;

    std::lock_guard<std::mutex> lock(g_mutex);
    return !g_notifyNames.empty() && std::chrono::steady_clock::now() < g_notifyUntil;
}

void Hacks::ProfileCheck::RenderOverlay()
{
    std::vector<std::string> names;
    {
        std::lock_guard<std::mutex> lock(g_mutex);

        if (g_notifyNames.empty())
            return;

        if (std::chrono::steady_clock::now() >= g_notifyUntil)
        {
            g_notifyNames.clear();
            return;
        }
        names = g_notifyNames;
    }

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImGuiIO& io = ImGui::GetIO();

    const float width = 340.0f;
    const float lineHeight = 18.0f;
    const float height = 44.0f + lineHeight * static_cast<float>(names.size());

    const ImVec2 boxMin(io.DisplaySize.x - width - 24.0f, 24.0f);
    const ImVec2 boxMax(boxMin.x + width, boxMin.y + height);

    dl->AddRectFilled(boxMin, boxMax, IM_COL32(18, 10, 12, 235), 8.0f);
    dl->AddRect(boxMin, boxMax, IM_COL32(255, 70, 70, 220), 8.0f, 0, 2.0f);

    dl->AddText(ImVec2(boxMin.x + 14.0f, boxMin.y + 12.0f), IM_COL32(255, 90, 90, 255),
                "Suspicious player(s) detected");

    float y = boxMin.y + 34.0f;
    for (const std::string& name : names)
    {
        dl->AddText(ImVec2(boxMin.x + 14.0f, y), IM_COL32(240, 240, 245, 255), name.c_str());
        y += lineHeight;
    }
}

void Hacks::ProfileCheck::RenderTab()
{
    ImGui::Indent(15.0f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);

    DrawSettings();

    ImGui::Dummy(ImVec2(0.0f, 4.0f));

    SectionHeader(ICON_PH_USERS, "Players");

    const std::vector<Entry> rows = SnapshotLobby();
    if (rows.empty())
        ImGui::TextDisabled("No players scanned yet.");

    for (const Entry& e : rows)
        DrawPlayerRow(e);

    ImGui::Dummy(ImVec2(0.0f, 8.0f));
}
#endif