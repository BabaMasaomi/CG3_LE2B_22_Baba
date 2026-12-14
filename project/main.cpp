#include <App/Game.h>

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Game game;

	// ゲームの初期化
	game.Initialize();

	// ウィンドウのxボタンが押されるまでループ
	while (true) {
		// 更新処理
		game.Update();
		// 描画処理
		game.Draw();
		// 終了リクエストを受け取ったらループを抜ける
		if (game.IsEndRequst()) {
			break;
		}
	}
	// ゲームの終了
	game.Finalize();

	return 0;
}