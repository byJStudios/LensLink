//! Synthetic HEVC fixture test, generated with x265, no personal images.
use plugcam::decode::H264Decoder;
fn main(){
    let bytes=include_bytes!("../tests/lenslink-synthetic.hevc");
    let starts:Vec<_>=bytes.windows(6).enumerate().filter_map(|(i,w)|(w==[0,0,0,1,0x46,1]).then_some(i)).collect();
    assert_eq!(starts.len(),6);
    let mut d=H264Decoder::new_codec(128,72,true).expect("open HEVC decoder");
    println!("HEVC hardware={}",d.is_hardware());
    let mut count=0;
    d.decode(&bytes[7..91],0,&mut |_| {}).expect("separate VPS/SPS/PPS packet");
    for (i,&start) in starts.iter().enumerate(){
        let end=starts.get(i+1).copied().unwrap_or(bytes.len());
        d.decode(&bytes[if i==0 {91} else {start}..end],i as u64*33333,&mut |pic|{
            assert_eq!((pic.width,pic.height),(128,72));
            assert!(!pic.y.is_empty());
            count+=1;
        }).expect("HEVC access unit decode");
    }
    println!("Decoded {count} of 6 HEVC test frames");
    assert!(count>=4);
}
