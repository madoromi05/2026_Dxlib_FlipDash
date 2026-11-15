// プロシージャル音声生成ツール
#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <vector>

#ifdef _WIN32
#  include <direct.h>
#  define MKDIR(p) _mkdir(p)
#else
#  include <sys/stat.h>
#  define MKDIR(p) mkdir((p), 0755)
#endif

static constexpr double PI = 3.14159265358979323846;
static constexpr int    SR = 44100;


// WAV 書き出し（16-bit PCM mono）
static void WriteWav( const char* path, const std::vector<int16_t>& s )
{
    FILE* f = fopen( path, "wb" );
    if (!f) { printf( "ERROR: cannot write %s\n", path ); return; }

    auto w4 = [&]( uint32_t v ) { fwrite( &v, 4, 1, f ); };
    auto w2 = [&]( uint16_t v ) { fwrite( &v, 2, 1, f ); };

    uint32_t dataBytes = (uint32_t)(s.size() * 2);
    fwrite( "RIFF", 1, 4, f );  w4( 36 + dataBytes );
    fwrite( "WAVE", 1, 4, f );
    fwrite( "fmt ", 1, 4, f );  w4( 16 );
    w2( 1 );                     // PCM
    w2( 1 );                     // mono
    w4( SR );                    // sample rate
    w4( SR * 2 );                // byte rate
    w2( 2 );                     // block align
    w2( 16 );                    // bits per sample
    fwrite( "data", 1, 4, f );  w4( dataBytes );
    fwrite( s.data(), 2, s.size(), f );
    fclose( f );

    printf( "  -> %s  (%.2f s)\n", path, (double)s.size() / SR );
}


// 波形・ユーティリティ
static int16_t to16( double v )
{
    v = v < -1.0 ? -1.0 : v > 1.0 ? 1.0 : v;
    return static_cast<int16_t>( v * 32767.0 );
}
static double sqWave( double ph )
{
    return fmod( ph, 2.0 * PI ) < PI ? 1.0 : -1.0;
}
static double triWave( double ph )
{
    double t = fmod( ph, 2.0 * PI ) / PI; // [0, 2)
    return t < 1.0 ? t * 2.0 - 1.0 : 3.0 - t * 2.0;
}
static double rng() { return (double)rand() / RAND_MAX * 2.0 - 1.0; }

// ジャンプ音
//   正弦波の上昇周波数スイープ。
//   低域（220 Hz）から高域（660 Hz）へ指数的に上昇し、
//   指数減衰エンベロープで短く締める。
static std::vector<int16_t> MakeJump()
{
    const double dur = 0.18;
    const int    N   = static_cast<int>( SR * dur );
    const double f0  = 220.0, f1 = 660.0;

    std::vector<int16_t> out( N );
    double phase = 0.0;
    for (int i = 0; i < N; ++i)
    {
        double t    = static_cast<double>( i ) / SR;
        double freq = f0 * pow( f1 / f0, t / dur );
        double env  = exp( -t * 10.0 ) * 0.85;
        out[i] = to16( sin( phase ) * env );
        phase += 2.0 * PI * freq / SR;
    }
    return out;
}

// ストンプ（踏みつけ）音
//   低域サイン波（周波数が急落）と冒頭のノイズバーストを合成。
static std::vector<int16_t> MakeStomp()
{
    const double dur = 0.24;
    const int    N   = static_cast<int>( SR * dur );

    std::vector<int16_t> out( N );
    double phase = 0.0;
    for (int i = 0; i < N; ++i)
    {
        double t    = static_cast<double>( i ) / SR;
        double freq = 140.0 * exp( -t * 40.0 ) + 55.0;
        double env  = exp( -t * 16.0 ) * 0.90;

        double thud  = sin( phase ) * 0.72;
        double burst = rng() * exp( -t * 90.0 ) * 0.35; // 冒頭だけのノイズ
        out[i] = to16( ( thud + burst ) * env );
        phase += 2.0 * PI * freq / SR;
    }
    return out;
}

// ダメージ音
//   矩形波（ファミコン系の「ブッ」音）が
//   高域から低域へスライドし、トレモロで揺れながら減衰する。
static std::vector<int16_t> MakeDamage()
{
    const double dur = 0.38;
    const int    N   = static_cast<int>( SR * dur );

    std::vector<int16_t> out( N );
    double phase = 0.0;
    for (int i = 0; i < N; ++i)
    {
        double t    = static_cast<double>( i ) / SR;
        double freq = 320.0 * exp( -t * 3.2 ) + 90.0;
        double trem = 1.0 + 0.20 * sin( 2.0 * PI * 22.0 * t ); // 小刻み振動
        double env  = ( 1.0 - t / dur ) * trem * 0.75;
        out[i] = to16( sqWave( phase ) * env );
        phase += 2.0 * PI * freq / SR;
    }
    return out;
}

// BGM  ─  A マイナーペンタトニック チップチューンループ
//   120 BPM / 4/4拍子 / 4小節 = 8秒ループ
//   メロディー：矩形波  ベース：三角波
static std::vector<int16_t> MakeBGM()
{
    const double BPM = 120.0;
    const double Q   = 60.0 / BPM;  // 四分音符 = 0.500 s
    const double H   = Q * 2.0;     // 二分音符 = 1.000 s
    const double E   = Q / 2.0;     // 八分音符 = 0.250 s

    // 音名 → 周波数
    const double G3=196.00, A3=220.00, C4=261.63, D4=293.66,
                 G4=392.00, A4=440.00, C5=523.25, D5=587.33,
                 E5=659.25, G5=784.00;

    struct Note { double freq, dur; };

    // ── メロディー（4小節）──
    const std::vector<Note> mel = {
        // 小節 1: E5-D5-C5-A4-C5
        { E5,E }, { D5,E }, { C5,Q }, { A4,Q }, { C5,Q },
        // 小節 2: A4(half) → G4(half)
        { A4,H }, { G4,H },
        // 小節 3: C5-D5-E5-G5-E5
        { C5,E }, { D5,E }, { E5,Q }, { G5,Q }, { E5,Q },
        // 小節 4: D5-C5-A4(half)
        { D5,Q }, { C5,Q }, { A4,H },
    };

    // ── ベースライン（4小節）──
    const std::vector<Note> bas = {
        { A3,H }, { A3,H },           // 小節 1
        { G3,H }, { G3,H },           // 小節 2
        { C4,H }, { C4,H },           // 小節 3
        { D4,Q }, { D4,Q }, { A3,H }, // 小節 4
    };

    // 総サンプル数を算出（メロディー長基準）
    double totalDur = 0.0;
    for (auto& n : mel) totalDur += n.dur;
    const int N = static_cast<int>( SR * totalDur );

    std::vector<double> mix( N, 0.0 );

    // ── メロディー描画（矩形波） ──
    {
        double phase = 0.0;
        int    idx   = 0;
        for (auto& n : mel)
        {
            int    ns  = static_cast<int>( SR * n.dur );
            double att = 0.008, rel = 0.05;
            for (int i = 0; i < ns && idx < N; ++i, ++idx)
            {
                double t   = static_cast<double>( i ) / SR;
                double env = 1.0;
                if      (t < att)             env = t / att;
                else if (t > n.dur - rel)     env = ( n.dur - t ) / rel;
                mix[idx] += sqWave( phase ) * env * 0.44;
                phase    += 2.0 * PI * n.freq / SR;
            }
        }
    }

    // ── ベース描画（三角波） ──
    {
        double phase = 0.0;
        int    idx   = 0;
        for (auto& n : bas)
        {
            int    ns  = static_cast<int>( SR * n.dur );
            double rel = 0.08;
            for (int i = 0; i < ns && idx < N; ++i, ++idx)
            {
                double t   = static_cast<double>( i ) / SR;
                double env = ( t > n.dur - rel ) ? ( n.dur - t ) / rel : 1.0;
                mix[idx] += triWave( phase ) * env * 0.28;
                phase    += 2.0 * PI * n.freq / SR;
            }
        }
    }

    // ループ境界のクリックノイズを防ぐため 10ms フェードイン/アウト
    int fade = static_cast<int>( SR * 0.010 );
    for (int i = 0; i < fade && i < N; ++i)
    {
        double r = static_cast<double>( i ) / fade;
        mix[i]           *= r;
        mix[N - 1 - i]   *= r;
    }

    std::vector<int16_t> out( N );
    for (int i = 0; i < N; ++i)
        out[i] = to16( mix[i] * 0.85 );
    return out;
}

// エントリポイント
int main()
{
    MKDIR( "Sound" );
    printf( "Generating sound files into Sound/ ...\n" );

    WriteWav( "Resorce/Sound/se_jump.wav",    MakeJump()   );
    WriteWav( "Resorce/Sound/se_stomp.wav",   MakeStomp()  );
    WriteWav( "Resorce/Sound/se_damage.wav",  MakeDamage() );
    WriteWav( "Resorce/Sound/bgm_battle.wav", MakeBGM()    );

    printf( "Done.\n" );
    return 0;
}
