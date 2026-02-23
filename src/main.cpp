#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

// ----------------------------
// Time helpers (requested: <ctime> + "MM:SS" style)
// ----------------------------

struct LyricLine
{
    std::tm      start{}; // tm_min + tm_sec are used
    std::tm      end{};   // tm_min + tm_sec are used
    std::string  text;
};

static std::tm tmFromMMSS(std::string_view mmss)
{
    // Accepts "MM:SS" (e.g., "00:24")
    // We only use tm_min and tm_sec.
    std::tm t{};

    auto isDigit = [](char ch) { return ch >= '0' && ch <= '9'; };

    if (mmss.size() < 4)
        return t;

    int mm = 0;
    int ss = 0;

    // Minimal tolerant parser:
    // - allows 1 or 2 digit minutes ("0:24" or "00:24")
    // - requires ':'
    {
        std::string s(mmss);
        const auto colon = s.find(':');
        if (colon == std::string::npos)
            return t;

        auto ms = s.substr(0, colon);
        auto ssStr = s.substr(colon + 1);

        if (ms.empty() || ssStr.empty())
            return t;

        for (char ch : ms)
            if (!isDigit(ch))
                return t;
        for (char ch : ssStr)
            if (!isDigit(ch))
                return t;

        mm = std::stoi(ms);
        ss = std::stoi(ssStr);
    }

    mm = std::max(0, mm);
    ss = std::clamp(ss, 0, 59);

    t.tm_min = mm;
    t.tm_sec = ss;
    return t;
}

/*
static std::tm tmFromSeconds(int totalSeconds)
{
    totalSeconds = std::max(0, totalSeconds);
    const int mm = totalSeconds / 60;
    const int ss = totalSeconds % 60;

    std::tm t{};
    t.tm_min = mm;
    t.tm_sec = ss;
    return t;
}
*/

static int secondsFromTm(const std::tm& t)
{
    return std::max(0, t.tm_min) * 60 + std::clamp(t.tm_sec, 0, 59);
}

static float clamp01(float x)
{
    return std::clamp(x, 0.0f, 1.0f);
}

static std::uint8_t toAlpha8(float a01)
{
    a01 = clamp01(a01);
    const float v = a01 * 255.0f;
    return static_cast<std::uint8_t>(std::lround(v));
}

// ----------------------------
// Asset resolution helper
// ----------------------------

static fs::path findAsset(const fs::path& leaf)
{
    // Try a few reasonable places so you can run from IDE, build dir, etc.
    // Priority order:
    //   1) ./leaf
    //   2) ./assets/leaf
    //   3) ../assets/leaf
    //   4) ./shaders/leaf (for shaders)
    //   5) ../shaders/leaf
    const std::vector<fs::path> candidates = {
        leaf,
        fs::path("assets") / leaf,
        fs::path("..") / "assets" / leaf,
        fs::path("shaders") / leaf,
        fs::path("..") / "shaders" / leaf,
    };

    for (const auto& c : candidates)
    {
        std::error_code ec;
        if (fs::exists(c, ec))
            return c;
    }

    // Fall back to the leaf (lets SFML's error output mention the intended filename)
    return leaf;
}

// ----------------------------
// Layout helpers
// ----------------------------

static void centerOrigin(sf::Sprite& s)
{
    const auto b = s.getLocalBounds();
    s.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
}

static void centerOrigin(sf::Text& t)
{
    const auto b = t.getLocalBounds();
    t.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
}

static void scaleSpriteToWidth(sf::Sprite& s, float targetWidth)
{
    const auto b = s.getLocalBounds();
    if (b.size.x <= 0.0f)
        return;
    const float k = targetWidth / b.size.x;
    s.setScale({k, k});
}

static void stretchSpriteToSize(sf::Sprite& s, sf::Vector2u target)
{
    const auto ts = s.getTexture().getSize();
    if (ts.x == 0 || ts.y == 0)
        return;
    s.setScale({target.x / static_cast<float>(ts.x), target.y / static_cast<float>(ts.y)});
    s.setPosition({0.0f, 0.0f});
}


static std::vector<LyricLine> makePlaceholderLyrics()
{
    std::vector<LyricLine> out;
    out.reserve(34);

    auto add = [&](std::string start, std::string end, std::string s)
    {
        LyricLine line;
        line.start = tmFromMMSS(start);
        line.end   = tmFromMMSS(end);
        line.text  = std::move(s);
        out.push_back(std::move(line));
    };

    add("00:24", "00:30", "The galaxies are trembling with a heavy weight");
    add("00:31", "00:37", "A pulse that hammers at the iron gate");
    add("00:39", "00:45", "Beyond the frozen stars where silence used to dwell");
    add("00:46", "00:52", "There is a fever rising from a broken shell");
    add("00:53", "01:00", "It pushes through the marrow and the dusty clay");
    add("01:00", "01:11", "Demanding every shadow find a way to play");
    add("01:11", "01:18", "Unchain the titan from the hollow deep");
    add("01:19", "01:25", "Awaken giants from their ancient sleep");
    add("01:26", "01:33", "To birth the visions that the laws forbid");
    add("01:33", "01:40", "Unveil the lightning that the darkness hid");
    add("01:40", "01:47", "An outlawed canvas blooming in the night");
    add("01:47", "02:00", "To set the deadened universe alight");
    add("02:01", "02:06", "The boundaries are brittle like a weathered bone");
    add("02:07", "02:14", "The seeds of madness are the ones we've sown");
    add("02:15", "02:22", "No map can hold the fury of a mind unspun");
    add("02:22", "02:27", "The revolution of a second sun");
    add("02:30", "02:37", "We tear the fabric till the seams dissolve");
    add("02:37", "02:49", "Watching the stagnant orbits all revolve");
    add("02:51", "02:56", "The prophets of the status quo are turning pale");
    add("02:57", "03:03", "As unmapped oceans swell behind the veil");
    add("03:05", "03:11", "A masterpiece is screaming to be finally known");
    add("03:12", "03:18", "Carved from a meteor on a jagged throne");
    add("03:19", "03:25", "It does not ask for permission to exist");
    add("03:26", "03:37", "It simply rises through the velvet mist");
    add("03:37", "03:45", "The void is starving for a splash of fire");
    add("03:45", "03:52", "To lift the wreckage of the old empire");
    add("03:52", "03:59", "A reckless blooming in the cold expanse");
    add("03:59", "04:06", "Leading the wreckage in a frantic dance");
    add("04:06", "04:13", "Unchain the titan from the hollow deep");
    add("04:13", "04:20", "Awaken giants from their ancient sleep");
    add("04:20", "04:27", "To birth the visions that the laws forbid");
    add("04:27", "04:35", "Unveil the lightning that the darkness hid");
    add("04:35", "04:41", "An outlawed canvas blooming in the night");
    add("04:41", "04:54", "To set the deadened universe alight");

    return out;
}

static int lastLyricEndSeconds(const std::vector<LyricLine>& lyrics)
{
    // "Unset" lines (end <= start) do NOT contribute to the computed last end time.
    // This matters when you temporarily leave everything at 00:00.

    int  last  = 0;
    bool found = false;

    for (const auto& l : lyrics)
    {
        const int s0 = secondsFromTm(l.start);
        const int s1 = secondsFromTm(l.end);
        if (s1 > s0)
        {
            last = std::max(last, s1);
            found = true;
        }
    }

    return found ? last : 0;
}

// ----------------------------
// Main
// ----------------------------

int main()
{
    // Use const char* here to keep std::filesystem::path construction painless.
    constexpr const char* kBackgroundFile = "Theme-Song-Background-v1.png";
    constexpr const char* kLogoFile       = "AstroCosmic Systems LOGO - 225x225.png";
    constexpr const char* kFontFile       = "NovaSquare-Regular.ttf";
    constexpr const char* kTitleFontFile  = "Rye-Regular.ttf";
    constexpr const char* kSongFile       = "Cosmic Scream of Creation - V1.mp3";
    constexpr const char* kShaderFile     = "scramble.frag";

    // Timing knobs
    // NOTE: The show is started by a keypress, but the window is fullscreen immediately.
    //       On start: ONLY the animated background fades in.
    //       After 4 seconds: fade in logo + titles.
    constexpr float kBackgroundFadeInSeconds       = 3.0f;
    constexpr float kOverlayFadeInDelaySeconds     = 4.0f;
    constexpr float kOverlayFadeInSeconds          = 3.0f;
    constexpr float kIntroFadeOutStartSongSeconds  = 19.0f;
    constexpr float kIntroFadeOutDurationSeconds   = 3.0f;
    constexpr float kLyricsStartSongSeconds        = 23.0f;
    constexpr float kFinalMessageFadeInSeconds     = 2.0f;
    constexpr float kFinalBgHoldSeconds            = 4.0f;
    constexpr float kFinalBackgroundFadeOutSeconds = 3.0f;
    constexpr float kFinalTextHoldSeconds          = 10.0f;
    constexpr float kFinalTextFadeOutSeconds       = 3.0f;
    constexpr float kDarkAfterFinalSeconds         = 10.0f;

    // Startup behavior:
    // - Load all assets first before drawing any background/logo imagery or playing audio,
    // - wait for a keypress (ESC still exits immediately).
    constexpr bool  kWaitForKeyBeforeStart = true;

    // Window (fullscreen immediately)
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktop, "AstroCosmic Systems (tm)", sf::State::Fullscreen);
    window.setFramerateLimit(30);

    if (!sf::Shader::isAvailable())
    {
        std::cerr << "Shaders aren't available on this system.\n";
        return 1;
    }

    // Load textures
    sf::Texture backgroundTex;
    if (!backgroundTex.loadFromFile(findAsset(kBackgroundFile)))
    {
        std::cerr << "Failed to load " << kBackgroundFile << "\n";
        return 1;
    }

    sf::Texture logoTex;
    if (!logoTex.loadFromFile(findAsset(kLogoFile)))
    {
        std::cerr << "Failed to load " << kLogoFile << "\n";
        return 1;
    }

    // Load font
    sf::Font font;
    if (!font.openFromFile(findAsset(kFontFile)))
    {
        std::cerr << "Failed to load " << kFontFile << "\n";
        return 1;
    }

    // Load title font (optional - fall back to regular font if missing)
    sf::Font titleFont;
    if (!titleFont.openFromFile(findAsset(kTitleFontFile)))
    {
        std::cerr << "Failed to load " << kTitleFontFile << ", falling back to " << kFontFile << " for titles\n";
        titleFont = font;
    }

    // Load music (MP3 decoding is supported in SFML 3; file must exist at runtime)
    sf::Music music;
    if (!music.openFromFile(findAsset(kSongFile)))
    {
        std::cerr << "Failed to open " << kSongFile << "\n";
        return 1;
    }

    // Load shader
    sf::Shader shader;
    if (!shader.loadFromFile(findAsset(fs::path("shaders") / fs::path(kShaderFile)), sf::Shader::Type::Fragment))
    {
        // Try "scramble.frag" in working dir too
        if (!shader.loadFromFile(findAsset(kShaderFile), sf::Shader::Type::Fragment))
        {
            std::cerr << "Failed to load shader " << kShaderFile << "\n";
            return 1;
        }
    }

    // Render texture (scene -> shader input)
    sf::RenderTexture sceneRT;
    if (!sceneRT.resize(window.getSize()))
    {
        std::cerr << "Failed to resize render texture to initial window size.\n";
        return 1;
    }

    // Drawables that MUST be constructed with a resource in SFML 3
    sf::Sprite bgSprite(backgroundTex);
    sf::Sprite logoSceneSprite(logoTex);   // drawn into iChannel0 (pun intended) for shader processing
    sf::Sprite logoOverlaySprite(logoTex); // crisp logo on top

    sf::Text introTitle(font, "AstroCosmic Systems (tm) theme song", 60);
    introTitle.setFillColor(sf::Color::White);
    introTitle.setOutlineThickness(4.0f);
    introTitle.setOutlineColor(sf::Color(0, 0, 0, 220));

    sf::Text themeSongName(titleFont, "Cosmic Scream of Creation", 95);
    themeSongName.setFillColor(sf::Color(253, 232, 187, 255)); // Off-white with a slight warm tint
    themeSongName.setOutlineThickness(6.0f);
    themeSongName.setOutlineColor(sf::Color(0, 0, 0, 200));

    sf::Text lyricText(font, "", 60);
    lyricText.setFillColor(sf::Color::White);
    lyricText.setOutlineThickness(4.0f);
    lyricText.setOutlineColor(sf::Color(0, 0, 0, 200));

    sf::Text finalText(font, "The FUTURE is NOW!!!", 64);
    finalText.setFillColor(sf::Color(253, 232, 187, 255)); // Off-white with a slight warm tint
    finalText.setOutlineThickness(3.0f);
    finalText.setOutlineColor(sf::Color(0, 0, 0, 220));

    // Lyric schedule 
    std::vector<LyricLine> lyrics = makePlaceholderLyrics();

    // If the timeline is still unset (e.g., everything is 00:00), fall back to the
    // original demo pacing so the final message doesn't pop in at 00:02.
    constexpr int kDefaultLineStrideSec   = 5;
    constexpr int kDefaultLineDurationSec = 4;

    int lastLyricEnd = lastLyricEndSeconds(lyrics);
    const int lyricsStartSec = static_cast<int>(kLyricsStartSongSeconds);
    const int defaultLastLyricEnd =
        lyricsStartSec + (static_cast<int>(lyrics.size()) - 1) * kDefaultLineStrideSec + kDefaultLineDurationSec;

    if (lastLyricEnd < lyricsStartSec)
        lastLyricEnd = defaultLastLyricEnd;

    const float finalMessageStartSongSec = static_cast<float>(lastLyricEnd + 2); // "2 seconds after the last lyric is removed"

    // App timers
    sf::Clock showClock; // restarted on "start" and on loop-restart
    bool musicStarted = false;

    // A minimal "press any key" message (text only; no images drawn yet)
     sf::Text pressAnyKey(font, "Press any key to begin (ESC quits)", 32);
    // sf::Text pressAnyKey(font, "", 32); // Starting with empty message for recording purposes; uncomment the above line for easier testing without recording.
    pressAnyKey.setFillColor(sf::Color(253, 232, 187, 255)); // warm off-white
    pressAnyKey.setOutlineThickness(3.0f);
    pressAnyKey.setOutlineColor(sf::Color(0, 0, 0, 220));

    auto applyLayout = [&]()
    {
        const auto win = window.getSize();

        // Make the default view match window pixels
        window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {static_cast<float>(win.x), static_cast<float>(win.y)})));

        // Resize the render texture to match the window so gl_FragCoord maps 1:1 to the texture.
        // SFML 3: resize() is [[nodiscard]] (returns bool). Handle failures.
        if (!sceneRT.resize(win))
        {
            std::cerr << "sceneRT.resize(" << win.x << "," << win.y << ") failed.\n";
            window.close();
            return;
        }
        sceneRT.setView(sf::View(sf::FloatRect({0.f, 0.f}, {static_cast<float>(win.x), static_cast<float>(win.y)})));

        // Background fills the screen
        stretchSpriteToSize(bgSprite, win);

        // Centered logo sizing (both in-scene and overlay)
        const float logoTargetWidth = static_cast<float>(win.x) * 0.36f;
        scaleSpriteToWidth(logoSceneSprite, logoTargetWidth);
        scaleSpriteToWidth(logoOverlaySprite, logoTargetWidth);

        centerOrigin(logoSceneSprite);
        centerOrigin(logoOverlaySprite);

        // "Center of the screen" (as requested)
        logoSceneSprite.setPosition({win.x * 0.5f, win.y * 0.5f});
        logoOverlaySprite.setPosition({win.x * 0.5f, win.y * 0.5f});

        centerOrigin(themeSongName);
        themeSongName.setPosition({win.x * 0.5f, win.y * 0.08f});

        // Title below the logo
        centerOrigin(introTitle);
        // Use the logo's scaled height so the title always lands just beneath it.
        // (Also fixes the earlier "unused variable 'logoB'" warning.)
        //const auto logoB = logoOverlaySprite.getGlobalBounds();
        //const float titleGap = std::max(10.0f, win.y * 0.02f);
        const float titleY = win.y * 0.9f; // logoOverlaySprite.getPosition().y + (logoB.size.y * 0.5f) + titleGap;
        introTitle.setPosition({win.x * 0.5f, titleY});

        // Lyric line lower-third
        centerOrigin(lyricText);
        lyricText.setPosition({win.x * 0.5f, win.y * 0.90f});

        // Final message center
        centerOrigin(finalText);
        finalText.setPosition({win.x * 0.5f, win.y * 0.50f});
    };

    applyLayout();

    // ----------------------------
    // Gate: wait for a keypress BEFORE drawing any images or playing audio.
    // ----------------------------
    if (kWaitForKeyBeforeStart)
    {
        // Ensure timers/audio are idle while waiting.
        music.stop();
        musicStarted = false;

        // Center the prompt in the current window.
        centerOrigin(pressAnyKey);
        pressAnyKey.setPosition({window.getSize().x * 0.5f, window.getSize().y * 0.5f});

        bool started = false;
        while (window.isOpen() && !started)
        {
            while (const std::optional event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                {
                    window.close();
                }
                else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
                {
                    if (key->scancode == sf::Keyboard::Scancode::Escape)
                    {
                        window.close();
                    }
                    else
                    {
                        started = true;
                    }
                }
                else if (event->is<sf::Event::Resized>())
                {
                    // Keep the prompt centered if the window is resized before start.
                    window.setView(sf::View(sf::FloatRect({0.f, 0.f},
                                                     {static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y)})));
                    centerOrigin(pressAnyKey);
                    pressAnyKey.setPosition({window.getSize().x * 0.5f, window.getSize().y * 0.5f});
                }
            }

            // Black screen + text only (no textures/images drawn yet)
            window.clear(sf::Color::Black);
            window.draw(pressAnyKey);
            window.display();
        }

        if (!window.isOpen())
            return 0;

        // Reset the timeline so the show starts NOW (after the keypress).
        showClock.restart();
        musicStarted = false;
    }

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->scancode == sf::Keyboard::Scancode::Escape)
                    window.close();
            }
            else if (event->is<sf::Event::Resized>())
            {
                applyLayout();
            }
        }

        const float showTime = showClock.getElapsedTime().asSeconds();

        // 1) Background fades in first.
        const float bgFadeInAlpha = clamp01(showTime / kBackgroundFadeInSeconds);

        // Start the song when the BACKGROUND fade-in completes.
        if (!musicStarted && showTime >= kBackgroundFadeInSeconds)
        {
            // (Re)start from the beginning for each show cycle.
            music.stop();
            music.play();
            musicStarted = true;
        }

        const float songTime = (musicStarted ? music.getPlayingOffset().asSeconds() : 0.0f);

        // ----------------------------
        // Overlay (logo + titles): delayed fade-in, then fade-out at 00:19
        // ----------------------------
        float overlayAlpha = 0.0f;
        if (showTime >= kOverlayFadeInDelaySeconds)
        {
            overlayAlpha = clamp01((showTime - kOverlayFadeInDelaySeconds) / kOverlayFadeInSeconds);
        }

        // Fade out at 00:19 (song time), duration 3s.
        if (musicStarted && songTime >= kIntroFadeOutStartSongSeconds)
        {
            const float t = (songTime - kIntroFadeOutStartSongSeconds) / kIntroFadeOutDurationSeconds;
            overlayAlpha *= clamp01(1.0f - t);
        }

        // ----------------------------
        // Lyrics
        // ----------------------------
        bool showLyrics = musicStarted && (songTime >= kLyricsStartSongSeconds) && (songTime < finalMessageStartSongSec);

        std::string currentLyric;
        if (showLyrics)
        {
            for (const auto& line : lyrics)
            {
                const int s0 = secondsFromTm(line.start);
                const int s1 = secondsFromTm(line.end);

                if (songTime >= static_cast<float>(s0) && songTime < static_cast<float>(s1))
                {
                    currentLyric = line.text;
                    break;
                }
            }
        }

        // ----------------------------
        // Final message sequence + looping
        // ----------------------------
        float finalAlpha      = 0.0f;
        float backgroundAlpha = bgFadeInAlpha;
        bool  inFinalSequence = false;
        bool  restartShow     = false;

        if (musicStarted && (songTime >= finalMessageStartSongSec))
        {
            inFinalSequence = true;

            const float tf = songTime - finalMessageStartSongSec;

            // Final text: fade in, hold, fade out.
            finalAlpha = clamp01(tf / kFinalMessageFadeInSeconds);
            const float finalFadeOutStart = kFinalMessageFadeInSeconds + kFinalTextHoldSeconds;
            const float finalEnd = finalFadeOutStart + kFinalTextFadeOutSeconds;

            if (tf >= finalFadeOutStart)
            {
                const float t = (tf - finalFadeOutStart) / kFinalTextFadeOutSeconds;
                finalAlpha *= clamp01(1.0f - t);
            }
            if (tf >= finalEnd)
                finalAlpha = 0.0f;

            // Background: stay at 100% for 4 seconds, then fade out.
            float bgFactor = 1.0f;
            if (tf >= kFinalBgHoldSeconds)
            {
                const float t = (tf - kFinalBgHoldSeconds) / kFinalBackgroundFadeOutSeconds;
                bgFactor = clamp01(1.0f - t);
            }
            backgroundAlpha = bgFadeInAlpha * bgFactor;

            // After the final text has faded away: 10 seconds of darkness.
            if (tf >= finalEnd)
            {
                backgroundAlpha = 0.0f;

                const float darkT = tf - finalEnd;
                if (darkT >= kDarkAfterFinalSeconds)
                    restartShow = true;
            }
        }

        // During the final sequence (and the post-final darkness), suppress the overlay.
        // (Fixes compile error: 'inFinalSequence' must be declared before use.)
        if (inFinalSequence)
            overlayAlpha = 0.0f;

        // ----------------------------
        // Build iChannel0 (background then logo) into sceneRT
        // ----------------------------
        sceneRT.clear(sf::Color::Black);
        sceneRT.draw(bgSprite);
        //sceneRT.draw(logoSceneSprite);
        sceneRT.display();

        // ----------------------------
        // Draw shader-applied scene to window
        // ----------------------------
        shader.setUniform("iResolution", sf::Glsl::Vec2{static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y)});
        shader.setUniform("iTime", showTime);
        shader.setUniform("iChannel0", sf::Shader::CurrentTexture);

        sf::Sprite sceneSprite(sceneRT.getTexture());
        // Make sure it covers the window 1:1
        sceneSprite.setPosition({0.0f, 0.0f});

        // Alpha modulate the shader output through gl_Color in the fragment shader.
        sceneSprite.setColor(sf::Color(255, 255, 255, toAlpha8(backgroundAlpha)));

        window.clear(sf::Color::Black);
        window.draw(sceneSprite, &shader);

        // Overlay crisp logo + titles on top of animated background
        if (overlayAlpha > 0.0f)
        {
            const auto a = toAlpha8(overlayAlpha);
            logoOverlaySprite.setColor(sf::Color(255, 255, 255, a));

            introTitle.setFillColor(sf::Color(253, 232, 187, a)); // Off-white with a slight warm tint
            introTitle.setOutlineColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(a * (220.0f / 255.0f)))); // Match outline alpha to fill alpha

            themeSongName.setFillColor(sf::Color(253, 232, 187, a)); // Off-white with a slight warm tint
            themeSongName.setOutlineColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(a * (200.0f / 255.0f)))); // Match outline alpha to fill alpha

            window.draw(logoOverlaySprite);
            window.draw(introTitle);
            window.draw(themeSongName);
        }

        // Lyrics
        if (!currentLyric.empty())
        {
            lyricText.setString(currentLyric);
            centerOrigin(lyricText);
            lyricText.setFillColor(sf::Color(253, 232, 187, 255)); // Off-white with a slight warm tint
            window.draw(lyricText);
        }

        // Final message
        if (finalAlpha > 0.0f)
        {
            finalText.setFillColor(sf::Color(253, 232, 187, toAlpha8(finalAlpha)));
            finalText.setOutlineColor(sf::Color(0, 0, 0, toAlpha8(finalAlpha * (220.0f / 255.0f)))); // Match outline alpha to fill alpha
            window.draw(finalText);
        }

        window.display();

        // Automatic loop restart after the post-final darkness.
        if (restartShow)
        {
            music.stop();
            musicStarted = false;
            showClock.restart();
        }
    }

    return 0;
}
