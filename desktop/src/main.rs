use gpui_kit::component::{
    button::{Button, ButtonVariants},
    input::{Input, InputState},
    label::Label,
    tab::{Tab, TabBar},
    v_flex,
};

use gpui_kit::*;

struct MainTabs {
    active_tab: usize,
    tab_contents: Vec<String>,
}

impl MainTabs {
    fn render_tab_content(&self, cx: &mut Context<Self>) -> impl IntoElement {
        match self.active_tab {
            0 => div().child("Account content"),
            1 => div().child("Profile content"),
            2 => div().child("Settings content"),
            _ => div().child("Unknown content"),
        }
    }
}

impl Render for MainTabs {
    fn render(&mut self, _: &mut Window, cx: &mut Context<Self>) -> impl IntoElement {
        v_flex()
            .child(
                TabBar::new("underline-tabs")
                    .selected_index(self.active_tab)
                    .on_click(cx.listener(|view, index, _, cx| {
                        view.active_tab = *index;
                        cx.notify();
                    }))
                    .child(Tab::new().label("Account"))
                    .child(Tab::new().label("Profile"))
                    .child(Tab::new().label("Settings"))
            )
            .child(
                div()
                    .flex_1()
                    .p_4()
                    .child(self.render_tab_content(cx))
            )
    }
}

struct App {
    server_name: Entity<InputState>,
    main_tabs: Entity<MainTabs>,
}

impl App {
    fn new(window: &mut Window, context: &mut Context<Self>) -> Self {
        let server_name = context.new(|context| {
            InputState::new(window, context)
                .default_value("Test")
        });

        let main_tabs = context.new(|context|{
            MainTabs { active_tab: 0, tab_contents: ["s", "a"].map(String::from).into() }
        });

        Self { server_name, main_tabs }
    }
}

impl Render for App {
    fn render(&mut self, _: &mut Window, _: &mut Context<Self>) -> impl IntoElement {
        div()
            .flex()
            .flex_col()
            .size_full()
            .justify_center()
            .gap_2()
            .child(Input::new(&self.server_name))
            .child(self.main_tabs.clone())
            .child(Label::new("Hello, World!"))
            .child(
                Button::new("hello")
                    .primary()
                    .label("Click me")
                    .on_click(|_, _, _| println!("Clicked!")),
            )
    }
}

fn main() {
    application()
        .with_assets(assets::Assets)
        .run(|context| {
            init(context);

            open_window(WindowOptions::default(), context, |window, context| {
                context.new(|context| App::new(window, context))
            })
            .expect("Failed to open window");
        });
}
