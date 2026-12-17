mod warp;
use eframe::egui;
use image::{DynamicImage, ImageFormat};
use std::{collections::HashMap, path::PathBuf};
use warp::{render_warp, WarpOperation};

#[derive(Clone, Copy, PartialEq, Eq)]
enum Region { Face, Shoulders, Waist, Hips, Manual }
impl Region {
    fn label(self) -> &'static str { match self { Self::Face=>"Face", Self::Shoulders=>"Shoulders", Self::Waist=>"Waist", Self::Hips=>"Hips", Self::Manual=>"Manual push brush" } }
    fn anchor_y(self) -> f32 { match self { Self::Face=>0.22, Self::Shoulders=>0.38, Self::Waist=>0.58, Self::Hips=>0.70, Self::Manual=>0.5 } }
}

struct AutoportraitApp {
    source: Option<DynamicImage>,
    preview_texture: Option<egui::TextureHandle>,
    preview_size: [usize;2],
    path: Option<PathBuf>,
    region: Region,
    strength: f32,
    radius: f32,
    anchor: Option<(f32,f32)>,
    operations: Vec<WarpOperation>,
    region_ops: HashMap<&'static str,WarpOperation>,
    status: String,
    dirty: bool,
    drag_start: Option<(f32,f32)>,
}
impl Default for AutoportraitApp {
    fn default() -> Self {
        Self { source:None, preview_texture:None, preview_size:[0,0], path:None, region:Region::Face,
            strength:0.0, radius:220.0, anchor:None, operations:Vec::new(), region_ops:HashMap::new(),
            status:"No image loaded".into(), dirty:false, drag_start:None }
    }
}
impl AutoportraitApp {
    fn open(&mut self) {
        if let Some(path)=rfd::FileDialog::new().add_filter("Images",&["png","jpg","jpeg","tif","tiff","bmp","webp","gif"]).pick_file() {
            match image::open(&path) {
                Ok(img) => { self.source=Some(img); self.path=Some(path); self.operations.clear(); self.region_ops.clear();
                    self.anchor=None; self.status="Image loaded".into(); self.dirty=true; }
                Err(e)=>self.status=format!("Could not open image: {e}")
            }
        }
    }
    fn select_region(&mut self, region:Region) {
        self.region=region;
        if region==Region::Manual { self.anchor=None; }
        else if let Some(op)=self.region_ops.get(region.label()) {
            self.anchor=Some(op.center); self.strength=-op.strength*100.0; self.radius=op.radius;
        } else {
            self.anchor=self.source.as_ref().map(|im|(im.width() as f32*0.5,im.height() as f32*region.anchor_y()));
            self.strength=0.0; self.radius=220.0;
        }
        self.dirty=true;
    }
    fn operations(&mut self) -> Vec<WarpOperation> {
        if self.region!=Region::Manual {
            if let Some(center)=self.anchor {
                self.region_ops.insert(self.region.label(),WarpOperation::width(center,self.radius,-self.strength/100.0));
            }
        }
        let mut all=self.operations.clone();
        all.extend(self.region_ops.values().cloned());
        all
    }
    fn render_preview(&mut self, ctx:&egui::Context) {
        let Some(src)=self.source.as_ref() else { return };
        let scale=(1800.0/src.width().max(src.height()) as f32).min(1.0);
        let size=((src.width() as f32*scale).round().max(1.0) as u32,(src.height() as f32*scale).round().max(1.0) as u32);
        let small=if size.0!=src.width() || size.1!=src.height() { src.resize(size.0,size.1,image::imageops::FilterType::Lanczos3) } else { src.clone() };
        let sx=size.0 as f32/src.width() as f32; let sy=size.1 as f32/src.height() as f32;
        let ops=self.operations().into_iter().map(|mut o| { o.center.0*=sx; o.center.1*=sy; o.displacement.0*=sx; o.displacement.1*=sy; o.radius*= (sx+sy)*0.5; o }).collect::<Vec<_>>();
        let rendered=render_warp(&small,&ops).to_rgba8();
        let pixels=rendered.as_raw();
        let color=egui::ColorImage::from_rgba_unmultiplied([size.0 as usize,size.1 as usize],pixels);
        if let Some(tex)=self.preview_texture.as_mut() { tex.set(color,egui::TextureOptions::LINEAR); }
        else { self.preview_texture=Some(ctx.load_texture("portrait-preview",color,egui::TextureOptions::LINEAR)); }
        self.preview_size=[size.0 as usize,size.1 as usize];
        self.dirty=false;
    }
    fn export(&mut self) {
        let Some(src)=self.source.clone() else { self.status="Open an image first".into(); return };
        let default_name=self.path.as_ref().and_then(|p|p.file_stem()).and_then(|s|s.to_str()).map(|s|format!("{s}-edited.png")).unwrap_or("autoportrait-edited.png".into());
        if let Some(path)=rfd::FileDialog::new().set_file_name(default_name).add_filter("PNG",&["png"]).add_filter("JPEG",&["jpg","jpeg"]).add_filter("TIFF",&["tif","tiff"]).save_file() {
            let result=render_warp(&src,&self.operations());
            let format=match path.extension().and_then(|e|e.to_str()).unwrap_or("png").to_ascii_lowercase().as_str() {
                "jpg"|"jpeg"=>ImageFormat::Jpeg,"tif"|"tiff"=>ImageFormat::Tiff,_=>ImageFormat::Png
            };
            let saved=if format==ImageFormat::Jpeg { result.to_rgb8().save_with_format(&path,format) } else { result.save_with_format(&path,format) };
            self.status=match saved { Ok(())=>format!("Saved: {}",path.display()),Err(e)=>format!("Export failed: {e}") };
        }
    }
}
impl eframe::App for AutoportraitApp {
    fn update(&mut self,ctx:&egui::Context,_frame:&mut eframe::Frame) {
        egui::SidePanel::left("sidebar").exact_width(290.0).show(ctx,|ui| {
            ui.add_space(12.0); ui.heading("AUTOPORTAIT"); ui.label(egui::RichText::new("W A R P  /  STUDIO").color(egui::Color32::from_rgb(111,216,196)));
            ui.add_space(18.0);
            if ui.button("＋  Open image").clicked(){self.open();}
            ui.add_space(20.0); ui.label(egui::RichText::new("TRANSFORM").strong().color(egui::Color32::from_rgb(111,216,196)));
            let mut selected=self.region;
            egui::ComboBox::from_label("Anatomical area").selected_text(self.region.label()).show_ui(ui,|ui|{
                for r in [Region::Face,Region::Shoulders,Region::Waist,Region::Hips,Region::Manual] { ui.selectable_value(&mut selected,r,r.label()); }
            });
            if selected!=self.region { self.select_region(selected); }
            ui.add_space(8.0);
            ui.label("Click the center of the target area. In Manual mode, drag across the image to push pixels.");
            ui.add_space(14.0);
            ui.label(format!("Width  ·  {:+.0}%",self.strength));
            if ui.add(egui::Slider::new(&mut self.strength,-65.0..=65.0).suffix("%")).changed(){self.dirty=true;}
            ui.add_space(8.0); ui.label(format!("Influence radius  ·  {:.0} px",self.radius));
            if ui.add(egui::Slider::new(&mut self.radius,40.0..=900.0).suffix(" px")).changed(){self.dirty=true;}
            ui.add_space(20.0); ui.label(egui::RichText::new("WORKFLOW").strong().color(egui::Color32::from_rgb(111,216,196)));
            ui.label("Non-destructive editing. Preview is rendered from the original image. Export keeps full resolution.");
            ui.with_layout(egui::Layout::bottom_up(egui::Align::Min),|ui|{
                if ui.button("Export result").clicked(){self.export();}
                if ui.button("Reset all").clicked(){self.operations.clear();self.region_ops.clear();self.strength=0.0;self.radius=220.0;self.dirty=true;}
            });
        });
        egui::CentralPanel::default().show(ctx,|ui|{
            ui.horizontal(|ui|{ui.heading("Body & face reshape");ui.with_layout(egui::Layout::right_to_left(egui::Align::Center),|ui|{ui.label(egui::RichText::new(&self.status).color(egui::Color32::GRAY));});});
            ui.separator();
            if self.source.is_none() {
                ui.centered_and_justified(|ui|{ui.label("Open a photo to begin editing");});
            } else {
                if self.dirty { self.render_preview(ctx); }
                if let Some(tex)=self.preview_texture.as_ref() {
                    let available=ui.available_size();
                    let natural=egui::vec2(self.preview_size[0] as f32,self.preview_size[1] as f32);
                    let scale=(available.x/natural.x).min(available.y/natural.y).min(1.0);
                    let desired=natural*scale;
                    let response=ui.add(egui::Image::new((tex.id(),desired)).sense(egui::Sense::click_and_drag()));
                    if response.clicked() || response.drag_started() {
                        if let Some(pos)=response.interact_pointer_pos() {
                            let uv=(pos-response.rect.min)/response.rect.size();
                            let p=(uv.x.clamp(0.0,1.0)*self.source.as_ref().unwrap().width() as f32,uv.y.clamp(0.0,1.0)*self.source.as_ref().unwrap().height() as f32);
                            if self.region==Region::Manual { self.drag_start=Some(p); } else { self.anchor=Some(p);self.dirty=true; }
                        }
                    }
                    if response.drag_stopped() && self.region==Region::Manual {
                        if let (Some(start),Some(pos))=(self.drag_start.take(),response.interact_pointer_pos()) {
                            let uv=(pos-response.rect.min)/response.rect.size();
                            let end=(uv.x.clamp(0.0,1.0)*self.source.as_ref().unwrap().width() as f32,uv.y.clamp(0.0,1.0)*self.source.as_ref().unwrap().height() as f32);
                            self.operations.push(WarpOperation::push(start,end,self.radius));self.dirty=true;
                        }
                    }
                }
            }
        });
        if self.dirty { ctx.request_repaint(); }
    }
}
fn main()->eframe::Result<()> {
    let options=eframe::NativeOptions { viewport:egui::ViewportBuilder::default().with_inner_size([1180.0,780.0]).with_min_inner_size([850.0,600.0]), ..Default::default() };
    eframe::run_native("AUTOPORTRAIT / WARP",options,Box::new(|_cc|Ok(Box::<AutoportraitApp>::default())))
}
