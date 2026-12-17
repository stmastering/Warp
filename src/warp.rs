use image::{DynamicImage, Rgba, RgbaImage};

#[derive(Clone, Debug)]
pub struct WarpOperation {
    pub mode: WarpMode,
    pub center: (f32, f32),
    pub displacement: (f32, f32),
    pub radius: f32,
    pub strength: f32,
    pub feather: f32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum WarpMode { Width, Push }

impl WarpOperation {
    pub fn width(center: (f32, f32), radius: f32, strength: f32) -> Self {
        Self { mode: WarpMode::Width, center, displacement: (0.0, 0.0), radius, strength, feather: 0.72 }
    }
    pub fn push(start: (f32, f32), end: (f32, f32), radius: f32) -> Self {
        Self { mode: WarpMode::Push, center: start, displacement: (end.0-start.0, end.1-start.1), radius, strength: 0.0, feather: 0.72 }
    }
}

fn influence(distance: f32, radius: f32, feather: f32) -> f32 {
    if radius <= 0.0 || distance >= radius { return 0.0; }
    let t = (distance / radius).clamp(0.0, 1.0);
    let inner = 1.0 - feather.clamp(0.0, 1.0);
    if t <= inner { return 1.0; }
    let u = ((t-inner) / feather.max(1e-6)).clamp(0.0, 1.0);
    1.0 - u*u*(3.0-2.0*u)
}

pub fn render_warp(image: &DynamicImage, operations: &[WarpOperation]) -> DynamicImage {
    if operations.is_empty() { return image.clone(); }
    let src = image.to_rgba8();
    let (w,h) = src.dimensions();
    let mut out = RgbaImage::new(w,h);
    for y in 0..h {
        for x in 0..w {
            let (mut mx, mut my) = (x as f32, y as f32);
            for op in operations.iter().rev() {
                let dx = mx-op.center.0;
                let dy = my-op.center.1;
                let weight = influence((dx*dx+dy*dy).sqrt(), op.radius, op.feather);
                match op.mode {
                    WarpMode::Push => {
                        mx -= op.displacement.0 * weight;
                        my -= op.displacement.1 * weight;
                    }
                    WarpMode::Width => {
                        let scale = 1.0 + op.strength.clamp(-0.75,0.75)*weight;
                        mx = op.center.0 + dx*scale;
                        my = op.center.1 + dy*(1.0+(scale-1.0)*0.16);
                    }
                }
            }
            out.put_pixel(x,y, sample(&src, mx.clamp(0.0,(w-1) as f32), my.clamp(0.0,(h-1) as f32)));
        }
    }
    DynamicImage::ImageRgba8(out)
}

fn sample(src: &RgbaImage, x: f32, y: f32) -> Rgba<u8> {
    let (w,h)=src.dimensions();
    let x0=x.floor() as u32; let y0=y.floor() as u32;
    let x1=(x0+1).min(w-1); let y1=(y0+1).min(h-1);
    let fx=x-x0 as f32; let fy=y-y0 as f32;
    let p00=src.get_pixel(x0,y0).0; let p10=src.get_pixel(x1,y0).0;
    let p01=src.get_pixel(x0,y1).0; let p11=src.get_pixel(x1,y1).0;
    let mut result=[0u8;4];
    for c in 0..4 {
        let top=p00[c] as f32*(1.0-fx)+p10[c] as f32*fx;
        let bottom=p01[c] as f32*(1.0-fx)+p11[c] as f32*fx;
        result[c]=(top*(1.0-fy)+bottom*fy).round().clamp(0.0,255.0) as u8;
    }
    Rgba(result)
}

#[cfg(test)]
mod tests {
    use super::*;
    use image::{Rgba, RgbaImage};
    #[test] fn empty_operations_are_identity() {
        let mut img=RgbaImage::new(8,8); img.put_pixel(3,3,Rgba([255,0,0,255]));
        let src=DynamicImage::ImageRgba8(img);
        assert_eq!(render_warp(&src,&[]).to_rgba8(),src.to_rgba8());
    }
    #[test] fn zero_strength_is_identity() {
        let img=DynamicImage::ImageRgba8(RgbaImage::from_fn(16,16,|x,y| Rgba([x as u8,y as u8,0,255])));
        let op=WarpOperation::width((8.0,8.0),7.0,0.0);
        assert_eq!(render_warp(&img,&[op]).to_rgba8(),img.to_rgba8());
    }
    #[test] fn width_warp_changes_pixels() {
        let img=DynamicImage::ImageRgba8(RgbaImage::from_fn(32,32,|x,y| Rgba([x as u8,y as u8,0,255])));
        let out=render_warp(&img,&[WarpOperation::width((16.0,16.0),14.0,-0.5)]);
        assert_ne!(out.to_rgba8(),img.to_rgba8());
    }
    #[test] fn push_warp_changes_pixels() {
        let img=DynamicImage::ImageRgba8(RgbaImage::from_fn(32,32,|x,y| Rgba([x as u8,y as u8,0,255])));
        let out=render_warp(&img,&[WarpOperation::push((12.0,16.0),(18.0,16.0),12.0)]);
        assert_ne!(out.to_rgba8(),img.to_rgba8());
    }
}
