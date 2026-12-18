// -*- C++ -*-
// <rtc-template block="description">
/*!
 * @file  Field.cpp
 * @brief ModuleDescription
 *
 */
// </rtc-template>

#include "Field.h"
#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <math.h>
#include <algorithm>
#include <chrono>

#ifndef FIELD_IMAGE_DIR
#define FIELD_IMAGE_DIR "image"
#endif

namespace {
const double kSpriteScale = 0.1;
const double kWingAnimationSpeed = 1.0;
const cv::Scalar kTeamAColor(0, 0, 255);  // 偶数ID: 赤
const cv::Scalar kTeamBColor(255, 0, 0);  // 奇数ID: 青
const cv::Scalar kTeamAResultColor(35, 35, 245);
const cv::Scalar kTeamBResultColor(190, 75, 55);

bool isTeamAFairy(long fairyId)
{
    return fairyId % 2 == 0;
}
}

// table.tsv のデータをOpenCVのBGR形式（cv::Scalar）で配列化
static const std::vector<cv::Scalar> FAIRY_COLORS = {
    cv::Scalar(0, 0, 255),      // 1: 赤
    cv::Scalar(255, 80, 0),    // 2: 青
    cv::Scalar(0, 255, 255),    // 3: 黄
    cv::Scalar(0, 220, 0),      // 4: 緑
    cv::Scalar(0, 140, 255),    // 5: 橙
    cv::Scalar(255, 200, 0),    // 6: 水色
    cv::Scalar(0, 255, 150),    // 7: 黄緑
    cv::Scalar(180, 100, 255),  // 8: 桃色
    cv::Scalar(255, 0, 170),    // 9: 紫
    cv::Scalar(255, 0, 255),    // 10: マゼンタ
    cv::Scalar(255, 255, 0),    // 11: シアン
    cv::Scalar(0, 255, 100),    // 12: ライム
    cv::Scalar(80, 90, 255),    // 13: コーラル
    cv::Scalar(180, 220, 0),    // 14: ターコイズ
    cv::Scalar(255, 140, 200),  // 15: ラベンダー
    cv::Scalar(120, 200, 0),    // 16: エメラルド
    cv::Scalar(255, 180, 80),    // 17: スカイブルー
    cv::Scalar(120, 40, 255),    // 18: ローズ
    cv::Scalar(80, 255, 0),      // 19: ネオン緑
    cv::Scalar(140, 0, 220)     // 20: 赤紫
};

// Module specification
// <rtc-template block="module_spec">
#if RTM_MAJOR_VERSION >= 2
static const char* const field_spec[] =
#else
static const char* field_spec[] =
#endif
  {
    "implementation_id", "Field",
    "type_name",         "Field",
    "description",       "ModuleDescription",
    "version",           "1.0.0",
    "vendor",            "VenderName",
    "category",          "Category",
    "activity_type",     "PERIODIC",
    "kind",              "DataFlowComponent",
    "max_instance",      "1",
    "language",          "C++",
    "lang_type",         "compile",
    "conf.default.AdjustMode", "0",
    "conf.__widget__.AdjustMode", "radio",
    "conf.__constraints__.AdjustMode", "(0,1)",
    ""
  };
// </rtc-template>

/*!
 * @brief constructor
 * @param manager Maneger Object
 */
Field::Field(RTC::Manager* manager)
    // <rtc-template block="initializer">
  : RTC::DataFlowComponentBase(manager),
    m_AdjustMode(0),
    m_GameStateIn("ModeState", m_GameState),
    m_GameScoreIn("GameScore", m_GameScore),
    m_FairyDataIn("FairyData", m_FairyData),
    m_CupPositionIn("CupPosition", m_CupPosition),
    m_currentGameState(0),
    m_previousGameState(0),
    m_showGameScore(false)
    // </rtc-template>
{
}

/*!
 * @brief destructor
 */
Field::~Field()
{
}



RTC::ReturnCode_t Field::onInitialize()
{
  // Registration: InPort/OutPort/Service
  // <rtc-template block="registration">
  // Set InPort buffers
  addInPort("ModeState", m_GameStateIn);
  addInPort("GameScore", m_GameScoreIn);
  addInPort("FairyData", m_FairyDataIn);
  addInPort("CupPosition", m_CupPositionIn);
  
  // Set OutPort buffer

  
  // Set service provider to Ports
  
  // Set service consumers to Ports
  
  // Set CORBA Service Ports
  
  // </rtc-template>

  // <rtc-template block="bind_config">
  bindParameter("AdjustMode", m_AdjustMode, "0");
  // </rtc-template>

  
  return RTC::RTC_OK;
}

/*
RTC::ReturnCode_t Field::onFinalize()
{
  return RTC::RTC_OK;
}
*/


//RTC::ReturnCode_t Field::onStartup(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}


//RTC::ReturnCode_t Field::onShutdown(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}


RTC::ReturnCode_t Field::onActivated(RTC::UniqueId /*ec_id*/)
{
    m_currentGameState = 0;
    m_previousGameState = 0;
    m_showGameScore = false;
    cv::namedWindow("Game Field", cv::WINDOW_NORMAL);
    cv::setWindowProperty("Game Field", cv::WND_PROP_FULLSCREEN,
                          cv::WINDOW_FULLSCREEN);
    return RTC::RTC_OK;
}


RTC::ReturnCode_t Field::onDeactivated(RTC::UniqueId /*ec_id*/)
{
    // 開いている全てのOpenCVウィンドウを閉じる
    cv::destroyAllWindows();
    return RTC::RTC_OK;
}

void Field::drawTransparentImage(cv::Mat& bg, const cv::Mat& img, int centerX, int centerY, cv::Scalar fillColor) {
    int img_w = img.cols;
    int img_h = img.rows;
    int start_x = centerX - img_w / 2;
    int start_y = centerY - img_h / 2;

    for (int y = 0; y < img_h; ++y) {
        int map_y = start_y + y;
        if (map_y < 0 || map_y >= bg.rows) continue;

        for (int x = 0; x < img_w; ++x) {
            int map_x = start_x + x;
            if (map_x < 0 || map_x >= bg.cols) continue;

            cv::Vec4b pixel = img.at<cv::Vec4b>(y, x);
            double alpha = pixel[3] / 255.0;

            if (alpha > 0.0) {
                // 白い部分（255, 255, 255）なら指定の色に差し替える
                cv::Vec3b final_color;
                if (pixel[0] == 255 && pixel[1] == 255 && pixel[2] == 255) {
                    final_color = cv::Vec3b(fillColor[0], fillColor[1], fillColor[2]);
                }
                else {
                    final_color = cv::Vec3b(pixel[0], pixel[1], pixel[2]);
                }

                cv::Vec3b bg_pixel = bg.at<cv::Vec3b>(map_y, map_x);
                bg_pixel[0] = static_cast<uchar>((1.0 - alpha) * bg_pixel[0] + alpha * final_color[0]);
                bg_pixel[1] = static_cast<uchar>((1.0 - alpha) * bg_pixel[1] + alpha * final_color[1]);
                bg_pixel[2] = static_cast<uchar>((1.0 - alpha) * bg_pixel[2] + alpha * final_color[2]);
                bg.at<cv::Vec3b>(map_y, map_x) = bg_pixel;
            }
        }
    }
}

void Field::drawRotatedTransparentImage(cv::Mat& bg, const cv::Mat& img, int centerX, int centerY, cv::Scalar fillColor, double angle, const cv::Point& rotationOffset) {
    const double sprite_scale = kSpriteScale;
    cv::Mat scaled_img;
    cv::resize(img, scaled_img, cv::Size(), sprite_scale, sprite_scale, cv::INTER_AREA);

    // 回転中心を画像中心に、指定したオフセットを加える（1/2に縮小した画像に対して）
    cv::Point2f src_center(
        scaled_img.cols / 2.0F + static_cast<float>(rotationOffset.x * sprite_scale),
        scaled_img.rows / 2.0F + static_cast<float>(rotationOffset.y * sprite_scale));
    cv::Mat rot_mat = cv::getRotationMatrix2D(src_center, angle, 1.0); // 縮小率1.0で回転

    // 回転後の画像サイズを計算
    cv::Rect2f bbox = cv::RotatedRect(cv::Point2f(), scaled_img.size(), angle).boundingRect2f();
    rot_mat.at<double>(0, 2) += bbox.width / 2.0 - scaled_img.cols / 2.0;
    rot_mat.at<double>(1, 2) += bbox.height / 2.0 - scaled_img.rows / 2.0;

    cv::Mat rotated_img;
    cv::warpAffine(scaled_img, rotated_img, rot_mat, bbox.size(), cv::INTER_LINEAR, cv::BORDER_CONSTANT, cv::Scalar(0, 0, 0, 0));

    // centerX, centerYを中心に rotated_img を描画
    // 回転によってサイズが変わっているので、その中心が (centerX, centerY) になるように start_x, start_y を再計算
    int draw_centerX = centerX; // centerX はそのまま利用
    int draw_centerY = centerY; // centerY はそのまま利用

    // 描画処理は drawTransparentImage を再利用（rotated_imgは1/2サイズ＆回転済み）
    drawTransparentImage(bg, rotated_img, draw_centerX, draw_centerY, fillColor);
}

RTC::ReturnCode_t Field::onExecute(RTC::UniqueId /*ec_id*/)
{
    // ウィンドウが閉じられた場合も次フレームでフルスクリーン復帰する。
    if (cv::getWindowProperty("Game Field", cv::WND_PROP_VISIBLE) < 1.0) {
        cv::namedWindow("Game Field", cv::WINDOW_NORMAL);
        cv::setWindowProperty("Game Field", cv::WND_PROP_FULLSCREEN,
                              cv::WINDOW_FULLSCREEN);
    }

    // 実行周期に依存しない羽ばたき位相。速度1.0は従来の10 FPS時と同じ速度。
    using AnimationClock = std::chrono::steady_clock;
    static AnimationClock::time_point previous_animation_time = AnimationClock::now();
    static double animation_phase = 0.0;
    const AnimationClock::time_point animation_now = AnimationClock::now();
    const double animation_delta = std::max(
        0.0, std::min(0.1,
            std::chrono::duration<double>(animation_now - previous_animation_time).count()));
    previous_animation_time = animation_now;
    animation_phase += 2.5 * kWingAnimationSpeed * animation_delta;

    // 修正：上(0°)を基準とした、羽ばたき角度を計算
    // 右羽：70°〜100°（中心 85°、振幅 15°）※OpenCVは反時計回りが正なので、マイナスをかけて時計回りに制御
    double right_wing_angle = -(-10.0 + 15.0 * sin(animation_phase));

    // 左羽：290°〜250°（中心 270°、振幅 20°）※時計回りに直すと -270° 中心
    double left_wing_angle = -(10.0 - 20.0 * sin(animation_phase));

    // 各 InPort から最新データを読み込む
    if (m_GameStateIn.isNew()) {
        m_GameStateIn.read();
        // 新しい入力がない描画フレームでも、最後に受信したモードを維持する。
        m_currentGameState = m_GameState.data;
    }
    if (m_GameScoreIn.isNew()) {
        m_GameScoreIn.read();
        // 通常モードへの切替によってGameRunningがfalseになった場合にも
        // GameResultからスコアが届くため、対戦モード中だけ表示を許可する。
        m_showGameScore = (m_currentGameState == 1);
    }
    if (m_FairyDataIn.isNew()) {
        m_FairyDataIn.read();
    }
    if (m_CupPositionIn.isNew()) {
        m_CupPositionIn.read();
    }

    // 通知の到着順にかかわらず、通常モードではリザルトを表示しない。
    if (m_currentGameState != 1) {
        m_showGameScore = false;
    }
    m_previousGameState = m_currentGameState;

    // 画面の初期化（優しい緑色）
    cv::Mat field_img = cv::Mat(cv::Size(800, 600), CV_8UC3, cv::Scalar(0, 0, 0));

    if (m_AdjustMode != 0) {
        // 調整時に投影領域と、CupPositionから受信したコップ位置だけを表示する。
        for (int x = 0; x <= 800; x += 100)
            cv::line(field_img, cv::Point(x, 0), cv::Point(x, 599), cv::Scalar(60, 60, 60), 1);
        for (int y = 0; y <= 600; y += 100)
            cv::line(field_img, cv::Point(0, y), cv::Point(799, y), cv::Scalar(60, 60, 60), 1);
        for (CORBA::ULong i = 0; i < m_CupPosition.data.length(); ++i) {
            const cv::Point cup(static_cast<int>(m_CupPosition.data[i].x),
                                static_cast<int>(m_CupPosition.data[i].y));
            if (cup.x >= 0 && cup.x < 800 && cup.y >= 0 && cup.y < 600) {
                cv::circle(field_img, cup, 14, cv::Scalar(0, 255, 0), 3, cv::LINE_AA);
            }
        }
        cv::putText(field_img, "ADJUSTMENT MODE - CUP POSITIONS",
                    cv::Point(15, 30), cv::FONT_HERSHEY_SIMPLEX, 0.65,
                    cv::Scalar(255, 255, 255), 2);
        cv::imshow("Game Field", field_img);
        cv::waitKey(1);
        return RTC::RTC_OK;
    }

    // 画像ファイルは初回だけ読み込む。
    static cv::Mat body_png;
    static cv::Mat wing1_png;
    static cv::Mat wing2_png;
    static bool sprites_initialized = false;
    if (!sprites_initialized) {
        const std::string image_dir = FIELD_IMAGE_DIR;
        body_png = cv::imread(image_dir + "/body.png", cv::IMREAD_UNCHANGED);
        wing1_png = cv::imread(image_dir + "/wing1.png", cv::IMREAD_UNCHANGED);
        wing2_png = cv::imread(image_dir + "/wing2.png", cv::IMREAD_UNCHANGED);
        sprites_initialized = true;
    }

    if (body_png.empty() || wing1_png.empty() || wing2_png.empty()) {
        cv::putText(field_img, "ERROR: *.png files NOT found!", cv::Point(50, 300),
            cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 0, 255), 2);
    }
    else {
        // body画像も指定の0.1サイズに縮小
        cv::Mat scaled_body;
        const double sprite_scale = kSpriteScale;
        cv::resize(body_png, scaled_body, cv::Size(), sprite_scale, sprite_scale, cv::INTER_AREA);

        int num_of_fairies = static_cast<int>(m_FairyData.data.length());

        // 0.1サイズ縮小環境に合わせた、体からの羽の位置オフセット（ピクセル単位）
        // 実際の見た目に応じてここの数値を少し弄ると、完璧な脇の位置に吸着させられます。
        int wing_dx = -17; // 体の中心から左右にどれだけ離すか
        int wing_dy = -7;  // 体の中心から上下にどれだけずらすか（マイナスで上、プラスで下）

        if (num_of_fairies == 0) {
            // テスト表示用（1匹強制出現）
            int fx = 400;
            int fy = 300;
            cv::Scalar fairy_color = FAIRY_COLORS[0];

            // 羽の回転中心オフセットを(0,0)にして、羽自身の中心を軸にきれいに回転させる
            cv::Point zero_offset(0, 0);

            // 左右の脇の位置に座標をずらして描画する
            drawRotatedTransparentImage(field_img, wing1_png, fx + wing_dx, fy + wing_dy, fairy_color, right_wing_angle, cv::Point(40, 0));
            drawRotatedTransparentImage(field_img, wing2_png, fx - wing_dx, fy + wing_dy, fairy_color, left_wing_angle, cv::Point(-40, 0));
            drawTransparentImage(field_img, scaled_body, fx, fy, fairy_color);
        }
        else {
            // 通常のデータ受信ルート
            for (int i = 0; i < num_of_fairies; ++i) {
                if (m_FairyData.data[i].captured == true) continue;

                int fx = static_cast<int>(m_FairyData.data[i].x);
                int fy = static_cast<int>(m_FairyData.data[i].y);
                long fairy_id = m_FairyData.data[i].id;

                if (fx == 0 && fy == 0) {
                    fx = 400;
                    fy = 300;
                }

                cv::Scalar fairy_color;
                if (m_currentGameState == 1) {
                    fairy_color = isTeamAFairy(fairy_id)
                        ? kTeamAColor
                        : kTeamBColor;
                }
                else {
                    int color_idx = static_cast<int>(fairy_id % FAIRY_COLORS.size());
                    fairy_color = FAIRY_COLORS[color_idx];
                }

                cv::Point zero_offset(0, 0);

                // 左右の脇に配置して描画
                drawRotatedTransparentImage(field_img, wing1_png, fx + wing_dx, fy + wing_dy, fairy_color, right_wing_angle, cv::Point(40, 0));
                drawRotatedTransparentImage(field_img, wing2_png, fx - wing_dx, fy + wing_dy, fairy_color, left_wing_angle, cv::Point(-40, 0));
                drawTransparentImage(field_img, scaled_body, fx, fy, fairy_color);
            }
        }
    }

    if (m_currentGameState == 1 &&
        m_showGameScore &&
        m_GameScore.data.length() >= 2) {
        // 添付UIに合わせた左右分割のリザルト画面。
        const cv::Scalar result_background(31, 29, 30);
        field_img.setTo(result_background);

        const int title_font = cv::FONT_HERSHEY_TRIPLEX | cv::FONT_ITALIC;
        const int body_font = cv::FONT_HERSHEY_DUPLEX;
        auto draw_centered = [&field_img](const std::string& text, int center_x,
                                          int baseline_y, int font, double scale,
                                          const cv::Scalar& color, int thickness) {
            int baseline = 0;
            const cv::Size size = cv::getTextSize(text, font, scale, thickness, &baseline);
            cv::putText(field_img, text,
                        cv::Point(center_x - size.width / 2, baseline_y),
                        font, scale, color, thickness, cv::LINE_AA);
        };

        draw_centered("result", 400, 120, title_font, 2.6,
                      cv::Scalar(245, 245, 245), 4);
        cv::line(field_img, cv::Point(400, 145), cv::Point(400, 570),
                 cv::Scalar(65, 62, 63), 1, cv::LINE_AA);

        draw_centered("Team A", 200, 225, body_font, 1.65,
                      kTeamAResultColor, 4);
        draw_centered("Team B", 600, 225, body_font, 1.65,
                      kTeamBResultColor, 4);

        const std::string score_a = std::to_string(m_GameScore.data[0]);
        const std::string score_b = std::to_string(m_GameScore.data[1]);
        auto score_scale = [body_font](const std::string& score) {
            double scale = 6.5;
            int baseline = 0;
            while (scale > 2.0 &&
                   cv::getTextSize(score, body_font, scale, 10, &baseline).width > 330) {
                scale -= 0.25;
            }
            return scale;
        };
        draw_centered(score_a, 200, 465, body_font, score_scale(score_a),
                      kTeamAResultColor, 10);
        draw_centered(score_b, 600, 465, body_font, score_scale(score_b),
                      kTeamBResultColor, 10);

        std::string result_a = "draw";
        std::string result_b = "draw";
        if (m_GameScore.data[0] > m_GameScore.data[1]) {
            result_a = "win";
            result_b = "lose";
        }
        else if (m_GameScore.data[0] < m_GameScore.data[1]) {
            result_a = "lose";
            result_b = "win";
        }

        draw_centered(result_a, 200, 555, body_font, 1.45,
                      kTeamAResultColor, 4);
        draw_centered(result_b, 600, 555, body_font, 1.45,
                      kTeamBResultColor, 4);
    }

    cv::imshow("Game Field", field_img);
    cv::waitKey(1);

    return RTC::RTC_OK;
}

//RTC::ReturnCode_t Field::onAborting(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}


//RTC::ReturnCode_t Field::onError(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}


//RTC::ReturnCode_t Field::onReset(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}


//RTC::ReturnCode_t Field::onStateUpdate(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}


//RTC::ReturnCode_t Field::onRateChanged(RTC::UniqueId /*ec_id*/)
//{
//  return RTC::RTC_OK;
//}



extern "C"
{
 
  void FieldInit(RTC::Manager* manager)
  {
    coil::Properties profile(field_spec);
    manager->registerFactory(profile,
                             RTC::Create<Field>,
                             RTC::Delete<Field>);
  }
  
}
