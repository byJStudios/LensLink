// Native composition stays enabled. Only palette/corner attributes are changed.
// Resizing and caption movement use Tao/Tauri's native window APIs.
use tauri::WebviewWindow;
use std::ffi::c_void;
#[link(name="dwmapi")]
unsafe extern "system" {
    fn DwmSetWindowAttribute(hwnd:*mut c_void,attribute:u32,value:*const c_void,size:u32)->i32;
}
#[link(name="user32")]
unsafe extern "system" {
    fn GetSystemMenu(hwnd:*mut c_void,revert:i32)->*mut c_void;
    fn GetCursorPos(point:*mut Point)->i32;
    fn TrackPopupMenu(menu:*mut c_void,flags:u32,x:i32,y:i32,reserved:i32,hwnd:*mut c_void,rect:*const c_void)->u32;
    fn PostMessageW(hwnd:*mut c_void,message:u32,wparam:usize,lparam:isize)->i32;
}
#[repr(C)]struct Point { x:i32,y:i32 }

#[tauri::command]
pub fn apply_window_theme(window:WebviewWindow,theme:String,high_contrast:bool)->Result<(),String>{
    let (dark,border) = match theme.as_str(){
        "oled"=>(true,0x383030u32),
        "dark"=>(true,0x4b4141u32),
        "light"=>(false,0xded4d4u32),
        _=>return Err("Unknown theme".into()),
    };
    let hwnd=window.hwnd().map_err(|e|e.to_string())?.0;
    let dark_mode=if dark&&!high_contrast{1u32}else{0};
    let corner=if window.is_maximized().unwrap_or(false){1u32}else{2};
    let border=if high_contrast{0xffffffff}else{border};
    for (attribute,value) in [(20,dark_mode),(33,corner),(34,border)]{
        // Unsupported attributes on older Windows are non-fatal.
        unsafe{DwmSetWindowAttribute(hwnd,attribute,(&value as *const u32).cast(),4);}
    }
    Ok(())
}
#[tauri::command]
pub fn window_system_menu(window:WebviewWindow)->Result<(),String>{
    let w=window.clone();
    window.run_on_main_thread(move||{
        let Ok(hwnd)=w.hwnd() else{return};
        let hwnd=hwnd.0;
        unsafe{
            let menu=GetSystemMenu(hwnd,0);
            let mut p=Point{x:0,y:0};
            if menu.is_null()||GetCursorPos(&mut p)==0{return;}
            // TPM_RETURNCMD | TPM_RIGHTBUTTON; send only commands selected from this native menu.
            let cmd=TrackPopupMenu(menu,0x100|0x2,p.x,p.y,0,hwnd,std::ptr::null());
            if cmd!=0{PostMessageW(hwnd,0x0112,cmd as usize,0);}
        }
    }).map_err(|e|e.to_string())
}
