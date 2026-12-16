#include <raylib.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>

const int Screen_width =700;
const int Screen_height=800;

int score=0;
int highscore=0;

void load_highscore(){
    std::ifstream file("highscore.txt");
    if(file.is_open()){
        file>>highscore;
        file.close();
    }
    else highscore=0;
}

void save_highscore(){
    if(score>highscore){
        highscore=score;
        std::ofstream file("highscore.txt");
        if(file.is_open()){
            file<<highscore;
            file.close();
        }
    }
}

//assets link: https://petraheim.itch.io/breakout-pixelart
//used ChatGPT to split the assets

class Player{
    private:
        Color slider_color=DARKGRAY;
        float scale=1.5f;

        Texture2D slider_tex;
        Rectangle slider={};
    public:
        Rectangle get_rec() const {return slider;}
        Player(){
            slider_tex=LoadTexture("assets/long_slider.png");
            slider={
                Screen_width/2.0f-50,
                (float)(Screen_height-100),
                slider_tex.width*scale,
                slider_tex.height*scale
            };
        }
        void unload(){UnloadTexture(slider_tex);}
        void draw(){
            Rectangle src={
                0.0f,
                0.0f,
                (float)slider_tex.width,
                (float)slider_tex.height
            };
            DrawTexturePro(
                slider_tex,
                src,
                slider,
                {0.0f,0.0f},
                0.0f,
                WHITE
            );
        }
        void update(){
           int mouse_x=GetMouseX()-slider.width/2;
           if(mouse_x>=Screen_width-slider.width) slider.x=Screen_width-slider.width;
           else if(mouse_x<=0) slider.x=0;
           else slider.x=mouse_x;
        }
        
};

//make a struct so I can place more blocks in a line
struct block{
    Rectangle rec;
    bool show;
    int color_idx;
    bool do_break;
    int curr_frame=0;
    int frame_cnt=0;
};

enum BlockType {
    E,//empty
    C,//cyan
    R,//red
    G,//green
    Y,//yellow
    P,//purple
    O,//orange
    B,//brown
    GR//gray
};

class Blocks{
    private:
        //the block has 12 states
        const int frame_cnt=12;
        const int frame_speed=15;

        //store the blocks textures in a vector so we can iterate through them
        std::vector<Texture2D> breakable_textures;
        Texture2D gray_texture;
        float frame_width =0.0f;
        float frame_height=0.0f;

        //Blocks vector so we can draw,animate,etc for every block
        std::vector<block> blocks;
    public:
        std::vector<block>& get_blocks(){return blocks;}
        Blocks(){
            //load all textures and add them to the textures vec
            breakable_textures.push_back(LoadTexture("assets/cyan_block_particles.png"));   // 0 (CYAN - 1)
            breakable_textures.push_back(LoadTexture("assets/red_block_particles.png"));    // 1 (RED - 1)
            breakable_textures.push_back(LoadTexture("assets/green_block_particles.png"));  // 2 (GREEN - 1)
            breakable_textures.push_back(LoadTexture("assets/yellow_block_particles.png")); // 3 (YELLOW - 1)
            breakable_textures.push_back(LoadTexture("assets/purple_block_particles.png")); // 4 (PURPLE - 1)
            breakable_textures.push_back(LoadTexture("assets/orange_block_particles.png")); // 5 (ORANGE - 1)
            breakable_textures.push_back(LoadTexture("assets/brown_block_particles.png"));  // 6 (BROWN - 1)

            //gray blocks that dont break
            gray_texture=LoadTexture("assets/gray_blocks.png");

            //I use the first texture to load its width
            frame_width =(float)breakable_textures[0].width/frame_cnt;
            frame_height=(float)breakable_textures[0].height;

            const int rows=6;
            const int cols=12;

            //make the level
            int level_map[rows][cols];
            for(int r=0;r<rows;r++){
                for(int c=0;c<cols;c++){
                    int color=GR-r;
                    level_map[r][c]=color;
                }
            }

            //scale the texture
            float scale=1.8f;
            float block_width =frame_width*scale;
            float block_height=frame_height*scale;
            float padding=4.0f;

            float total_width=cols*(block_width+padding)-padding;
            float start_x=(Screen_width-total_width)/2.0f;
            float start_y=60.0f;

            for(int r=0;r<rows;r++){
                for(int c=0;c<cols;c++){
                    int type=level_map[r][c];
                    if(type==E) continue;

                    block curr_block;
                    curr_block.rec={
                        start_x+c*(block_width+padding),
                        start_y+r*(block_height+padding),
                        block_width,
                        block_height
                    };
                    curr_block.show=true;
                    curr_block.do_break=false;
                    curr_block.curr_frame=0;
                    curr_block.frame_cnt=0;
                    curr_block.color_idx=type-1;
                    
                    blocks.push_back(curr_block);
                }
            }
        }
        void update(){
            for(auto& curr_block:blocks){
                //if we dont need to show the block
                //we dont show it...
                if(curr_block.show==false) continue;

                if(curr_block.do_break&&curr_block.color_idx!=(GR-1)){
                    curr_block.frame_cnt++;
                    if(curr_block.frame_cnt>=(60/frame_speed)){
                        curr_block.frame_cnt=0;
                        curr_block.curr_frame++;

                        //hide block after animation finishes
                        if(curr_block.curr_frame>=frame_cnt){
                            curr_block.show=false;
                        }
                    }
                }
            }
        }
        void draw(){
            for(const auto& b:blocks){
                if(b.show==false) continue;

                if(b.color_idx==(GR-1)){
                    Rectangle src={
                        0.0f,
                        0.0f,
                        frame_width,
                        frame_height
                    };
                    DrawTexturePro(
                        gray_texture,
                        src,
                        b.rec,
                        {0,0},
                        0.0f,
                        WHITE
                    );
                }
                else{
                    Rectangle src={
                        b.curr_frame*frame_width,
                        0.0f,
                        frame_width,
                        frame_height
                    };
                    DrawTexturePro(
                        breakable_textures[b.color_idx],
                        src,
                        b.rec,
                        {0,0},
                        0.0f,
                        WHITE
                    );
                }
            }
        }
        void unload(){
            for (auto& tex:breakable_textures) UnloadTexture(tex);
            UnloadTexture(gray_texture);
        }
        
};

class Ball{
    private:
        float radius;
        Vector2 pos={
            Screen_width/2.0f,
            Screen_height-150
        };
        float speed_x=4.0f;
        float speed_y=4.0f;
        bool moving=false;

        bool terminate=false;

        Texture2D ball_tex;
        float scale=3.0f;
    public:
        Ball(){
            ball_tex=LoadTexture("assets/ball.png");
            radius=ball_tex.width/2.0f;
        }
        void unload(){UnloadTexture(ball_tex);}
        void check_collision_with_slider(const Player& player){
            Rectangle slider=player.get_rec();
            
            if(CheckCollisionCircleRec(pos,radius,slider)&&speed_y>0){
                speed_y*=-1;
                pos.y=slider.y-radius;

                float paddle_center=slider.x+slider.width/2.0f;
                float hit_offset=(pos.x-paddle_center)/(slider.width/2.0f);

                //add a little bit of randomness
                float jitter=GetRandomValue(-5,5)/10.0f;
                speed_x=(hit_offset*5.0f)+jitter;
            }
        }
        void check_collison_with_blocks(Blocks& blocks){
            for(auto& b:blocks.get_blocks()){
                if(!b.show||b.do_break) continue;

                if(CheckCollisionCircleRec(pos,radius,b.rec)){
                    if(b.color_idx!=(GR-1)) b.do_break=true;

                    //check which part of the block the ball has hit
                    float left  =(pos.x+radius)-b.rec.x;
                    float right =(b.rec.x+b.rec.width)-pos.x+radius;
                    float top   =(pos.y+radius)-b.rec.y;
                    float bottom=(b.rec.y+b.rec.height)-pos.y+radius;

                    float min_x=std::min(left,right);
                    float min_y=std::min(top,bottom);

                    if(min_x<min_y) speed_x*=-1;
                    else speed_y*=-1;

                    score+=5;
                    save_highscore();

                    break;
                }
            }
        }
        void update(const Player& player,Blocks& blocks){
            if(IsKeyPressed(KEY_SPACE)){
                moving=true;
            }
            if(!moving){
                //go along with the sliders x
                pos.x=player.get_rec().x+player.get_rec().width/2;
            }
            else{
                //if the ball hits the side it changes the direction
                if(pos.x+radius>=Screen_width){
                    speed_x*=-1;
                    pos.x=Screen_width-radius;
                } 
                else if(pos.x-radius<=0){
                    speed_x*=-1;
                    pos.x=0+radius;
                }

                if(pos.y-radius<=0){
                    speed_y*=-1;
                    pos.y=radius;
                }

                check_collision_with_slider(player);
                check_collison_with_blocks(blocks);

                pos.x+=speed_x;
                pos.y+=speed_y;

                if(pos.y+radius>=Screen_height) terminate=true;
            }
        }
        void draw(){
            Rectangle src={
                0.0f,
                0.0f,
                (float)ball_tex.width,
                (float)ball_tex.height
            };

            Rectangle ball={
                pos.x,
                pos.y,
                radius*scale,
                radius*scale
            };

            DrawTexturePro(
                ball_tex,
                src,
                ball,
                {radius,radius},
                0.0f,
                WHITE
            );
            

            if(!moving){
                DrawText(
                    "Press SPACE to start",
                    Screen_width/2.0f-150,
                    Screen_height-250,
                    30,
                    WHITE
                );
            }
        }
        bool is_over(){return terminate;}

        void reset(){ 
            pos={ Screen_width/2.0f, Screen_height-150 };
            moving=false;
            terminate=false;
        }
};

enum State{
    MENU,
    GAMEPLAY,
    GAMEOVER
};

int main(){
    InitWindow(Screen_width,Screen_height,"Arkanoid-clone");
    SetTargetFPS(60);

    Ball ball;
    Player player;
    Blocks blocks;

    int lives=0;

    State curr_state=MENU;

    Rectangle return_button={Screen_width/2-150,Screen_height/2+100,300,60};

    load_highscore();

    while(!WindowShouldClose()){
        
        if(curr_state==GAMEPLAY){
            player.update();
            blocks.update();
            ball.update(player,blocks);
            if(ball.is_over()){
                lives--;
                ball.reset();
            }
            if(lives==0) curr_state=GAMEOVER;

            BeginDrawing();

            ClearBackground(BLACK);
            player.draw();
            blocks.draw();
            ball.draw();

            DrawText(TextFormat("Lives: %i",lives),20,20,20,WHITE);
            DrawText(TextFormat("Score: %i",score),Screen_width-120,20,20,WHITE);

            EndDrawing();
        }
        if(curr_state==GAMEOVER){
            BeginDrawing();
            ClearBackground(BLACK);
            DrawText(
                "GAMEOVER",
                (Screen_width-MeasureText("GAMEOVER",50))/2,
                Screen_height/2-100,
                50,
                RED
            );
            Color return_button_color;
            if(CheckCollisionPointRec(GetMousePosition(),return_button)){
                return_button_color=DARKGRAY;
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) curr_state=MENU;
            }
            else return_button_color=GRAY;
            DrawRectangleRec(return_button,return_button_color);
            DrawText(
                "Return to menu",
                (Screen_width-MeasureText("Return to menu",30))/2,
                return_button.y+15,
                30,
                RAYWHITE
            );
            EndDrawing();
        }
        if(curr_state==MENU){
            Rectangle play_button={Screen_width/2-150,Screen_height/2,300,60};
            Color play_button_color;

            if(CheckCollisionPointRec(GetMousePosition(),play_button)){
                play_button_color=DARKGRAY;
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    lives=3;
                    score=0;
                    ball.reset();
                    curr_state=GAMEPLAY;
                }
            }
            else play_button_color=GRAY;

            BeginDrawing();
            ClearBackground(BLACK);

            DrawText(
                "ARKANOID",
                (Screen_width-MeasureText("ARKANOID",60))/2,
                180,
                60,
                RAYWHITE
            );

            DrawRectangleRec(play_button,play_button_color);
            DrawText(
                "Play",
                (Screen_width-MeasureText("Play",30))/2,
                play_button.y+15,
                30,
                RAYWHITE
            );

            DrawText(
                TextFormat("Highscore: %i",highscore),
                (Screen_width-MeasureText(TextFormat("Highscore: %i",highscore),25))/2,
                play_button.y+90,
                25,
                GOLD
            );

            EndDrawing();
        }
    }

    blocks.unload();
    ball.unload();
    player.unload();

    CloseWindow();

    return 0;
}
