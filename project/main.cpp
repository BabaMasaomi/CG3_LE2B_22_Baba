#include <GameManager.h>

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	GameManager gameManager;

	// ゲームの初期化
	gameManager.Initialize();

	// ウィンドウのxボタンが押されるまでループ
	while (true) {
		// 更新処理
		gameManager.Update();
		// 描画処理
		gameManager.Draw();
		// 終了リクエストを受け取ったらループを抜ける
		if (gameManager.IsEndRequst()) {
			break;
		}
	}
	// ゲームの終了
	gameManager.Finalize();

	return 0;
}