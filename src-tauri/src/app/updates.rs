//! Updates disabled for the independent LensLink development build.
use serde::Serialize;
use tauri::{AppHandle, State};
#[derive(Debug, Clone, Serialize, Default)]
#[serde(rename_all = "camelCase")]
pub struct UpdateView {
    phase: &'static str,
    version: Option<String>,
    notes: Option<String>,
    progress: Option<f32>,
    error: Option<String>,
    portable: bool,
}
#[derive(Default)]
pub struct Updates;
#[tauri::command]
pub fn update_state(_updates: State<Updates>) -> UpdateView {
    UpdateView { phase: "idle", portable: crate::portable::is_portable(), ..Default::default() }
}
#[tauri::command]
pub async fn check_for_updates(_app: AppHandle) {}
#[tauri::command]
pub async fn install_update(_app: AppHandle) -> Result<(), String> {
    Err("Updates are disabled in this development build".into())
}
