#include <SDL.h>
#include <OpenGLES/ES3/gl.h>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static std::string readFile(const std::string &p) { std::ifstream f(p); std::ostringstream s; s << f.rdbuf(); return s.str(); }
static std::string gameShaderSource(const std::string &src) {
  std::string text = src;
  bool disabled = text.find("\n//autoversion off\n") != std::string::npos ||
    text.rfind("//autoversion off\n", 0) == 0 ||
    (text.size() >= 19 && text.compare(text.size() - 19, 19, "\n//autoversion off") == 0);
  if(!disabled) {
    std::string glsl = reinterpret_cast<const char *>(glGetString(GL_SHADING_LANGUAGE_VERSION));
    std::string version = "#version "; bool found = false;
    for(char c : glsl) { if(!found && !std::isdigit(static_cast<unsigned char>(c))) continue;
      if(std::isspace(static_cast<unsigned char>(c))) break;
      if(std::isdigit(static_cast<unsigned char>(c))) { found = true; version += c; }
    }
    if(!found) throw std::runtime_error("Cannot synthesize GLSL version from device string: " + glsl);
    version += " es\n"; text = version + text;
  }
  return text;
}
static GLuint compile(const std::string &src, GLenum type, const std::string &name, bool &success) {
  std::string text=gameShaderSource(src);
  GLuint sh=glCreateShader(type); const char *p=text.c_str(); glShaderSource(sh,1,&p,nullptr); glCompileShader(sh);
  GLint ok=0,n=0; glGetShaderiv(sh,GL_COMPILE_STATUS,&ok); glGetShaderiv(sh,GL_INFO_LOG_LENGTH,&n);
  if(n>1){std::vector<char>b(n);glGetShaderInfoLog(sh,n,nullptr,b.data());std::cerr<<name<<" shader log: "<<b.data()<<"\n";}
  success = ok != 0; std::cout<<"SHADER "<<name<<(type==GL_VERTEX_SHADER?" VERTEX":" FRAGMENT")<<" COMPILE="<<(success?"OK":"FAIL")<<"\n";
  if(!ok) throw std::runtime_error(name+" shader compile failed"); return sh;
}
int main(int argc,char **argv) try {
  SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
  SDL_Window *w=SDL_CreateWindow("Starward M0",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,844,390,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
  if(!w) throw std::runtime_error(SDL_GetError()); SDL_GLContext ctx=SDL_GL_CreateContext(w); if(!ctx) throw std::runtime_error(SDL_GetError());
  std::cout<<"GL_VERSION="<<glGetString(GL_VERSION)<<"\nGLSL_VERSION="<<glGetString(GL_SHADING_LANGUAGE_VERSION)<<"\n";
  GLint maxTex=0,layers=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTex);glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS,&layers); std::cout<<"MAX_TEXTURE_SIZE="<<maxTex<<" ARRAY_LAYERS="<<layers<<"\n";
  const char *names[]={"sprite","batch","starfield","fog","fill","line","ring","pointer","outline","font","renderBuffer"};
  const std::string shaderRoot=std::string(SDL_GetBasePath())+"shaders/";
  for(auto name:names){ auto vs=readFile(shaderRoot+name+".vert"),fs=readFile(shaderRoot+name+".frag"); bool vc=false,fc=false; GLuint a=compile(vs,GL_VERTEX_SHADER,name,vc),b=compile(fs,GL_FRAGMENT_SHADER,name,fc),p=glCreateProgram();glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);GLint ok=0,n=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);glGetProgramiv(p,GL_INFO_LOG_LENGTH,&n);if(n>1){std::vector<char>x(n);glGetProgramInfoLog(p,n,nullptr,x.data());std::cerr<<name<<" link log: "<<x.data()<<"\n";}std::cout<<"PROGRAM "<<name<<" LINK="<<(ok?"OK":"FAIL")<<"\n";if(!ok)throw std::runtime_error(std::string(name)+" link failed");}
  // A visible, animated diagnostic scene with GLES3 clear/draw/present and resize handling.
  auto start=std::chrono::steady_clock::now(); bool running=true; int cycles=0; while(running){ SDL_Event e; while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)running=false; if(e.type==SDL_APP_WILLENTERBACKGROUND)++cycles; if(e.type==SDL_APP_DIDENTERFOREGROUND)std::cout<<"RETURN cycles="<<cycles<<"\n";}
    int ww,hh;SDL_GL_GetDrawableSize(w,&ww,&hh);glViewport(0,0,ww,hh);float t=std::chrono::duration<float>(std::chrono::steady_clock::now()-start).count();glClearColor(.015f,.025f,.12f,1);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glScissor((int)((.5f+.4f*std::sin(t))*ww)-20,hh/2-20,40,40);glEnable(GL_SCISSOR_TEST);glClearColor(.2f,.8f,1,0.8f);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);SDL_GL_SwapWindow(w);static bool logged=false;if(!logged){std::cout<<"FIRST_FRAME_MS="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";logged=true;}SDL_Delay(16); }
  SDL_GL_DeleteContext(ctx);SDL_DestroyWindow(w);SDL_Quit();return 0;
} catch(const std::exception&e){std::cerr<<"FATAL "<<e.what()<<"\n";return 1;}
