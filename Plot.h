#ifndef PLOT_H
#define PLOT_H
#include<easyx.h>
#include<conio.h>
#include<cmath>
#include <windef.h>
#include <thread>
#include <vector>
#include <mutex>
namespace Myplot
{
	class myGraph
	{
		const double PI = 2.0 * acos(0);
		const float xasp_s = 2.0;
		const float yasp_s = 2.0;
		int width = 0, height = 0;
		//画布中心的物理坐标
		int origin_x_s = 0, origin_y_s = 0;
		//画图坐标系的原点坐标
		int origin_x = 0, origin_y = 0;

		//画图图形缩放比例
		float xasp = xasp_s, yasp = yasp_s;
		int numbers_single = 0;
		HWND windows;

		DWORD* pBuffer = NULL;					// 显示缓冲区指针

	public:
		int mouse_position_x = 0, mouse_position_y = 0;
		//初始化绘图环境
		myGraph()
		{}
		void init(const int width, const int height)
		{
			this->width = width;
			this->height = height;
			numbers_single = 0;
			origin_x_s = width / 2 + 25, origin_y_s = height / 2 + 25;
			origin_x = origin_x_s; origin_y = origin_y_s;
			windows = initgraph(width + 50, height + 50, EX_SHOWCONSOLE | EX_DBLCLKS);	// 创建绘图窗口，大小为 640x480 像素
			// 获取显示缓冲区指针
			pBuffer = GetImageBuffer(NULL);
			makepixe();
		}
		~myGraph()
		{
			release();
		}
		//addx和addy是在逻辑坐标下，位移方向
		void move_originxy(int addx, int addy)
		{
			origin_x += addx;
			origin_y -= addy;
		}
		//将逻辑原点变为初始值
		void reset_originxy()
		{
			origin_x = origin_x_s;
			origin_y = origin_y_s;
			xasp = xasp_s;
			yasp = yasp_s;
		}
		//制作坐标系
		void makepixe()
		{
			setaspectratio(1, 1);//设置x轴向右为正，y轴向下为正。
			setbkcolor(WHITE);//设置绘图背景颜色
			cleardevice();// 清空屏幕,让当前设置的背景颜色填充
			setbkmode(TRANSPARENT);//指定图案填充和文字输出时的背景模式
			//画出x轴和y轴
			//dark();
			setorigin(origin_x, origin_y);//设置中心位置为原点。物理坐标
			setlinecolor(BLACK);//设置线的颜色为黑色
			setlinestyle(PS_SOLID);
			line(-1 * width / 2, 0, width / 2, 0);//x轴,物理坐标
			line(0, -1 * height / 2, 0, height / 2);//y轴,物理坐标
			setfillcolor(BLACK);//设置填充颜色
			solidcircle(0, 0, 5);//画出坐标原点
			solidcircle(width / 2, 0, 4);//画出x轴方向(x,y,R);
			solidcircle(0, -1 * height / 2, 4);//画出x轴方向(x,y,R);
			//显示坐标轴的最大度量值，字符串显示需要在物理坐标下才能正常显示
			wchar_t sx[200], sy[200];//文字在物理坐标下才能正常显示
			swprintf_s(sx, L"Xmax=%.2f\0", float(width / 2 * xasp));
			swprintf_s(sy, L"Ymax=%.2f\0", float(height / 2 * yasp));
			settextstyle(10, 0, _T("Courier"));	// 设置字体
			settextcolor(BLACK);//文字颜色
			outtextxy(( width / 2 - 65 ), 2, sx);//在x轴末端表明度量值
			outtextxy(2, ( -1 * height / 2 - 16 ), sy);//在y轴末端表明度量值
		}
		//主动清除内容
		void release()
		{
			//cleardevice();
			closegraph();
		}
		//清除坐标系图像
		void clear()
		{
			//cleardevice( );
			makepixe();
			numbers_single = 0;
		}
		void Plot(const float* x, const float* y, int data_size, COLORREF color, float xasp0 = 1.0, float yasp0 = 1.0)
		{
			if (( data_size < 0 ) || ( data_size == 0 ))
				return;
			numbers_single++;
			setaspectratio(1, 1); // 物理坐标系
			setlinecolor(color);
			setlinestyle(PS_SOLID);

			//std::vector<POINT> pts(data_size);
			POINT* pts = new POINT[data_size];
			for (int i = 0; i < data_size; ++i)
			{
				pts[i].x = x[i] * xasp0 / xasp;
				pts[i].y = -y[i] * yasp0 / yasp;
			}
			polyline(pts, data_size);
			delete[] pts;


		}
		int Get_Mouse_Message()
		{
			//获取一条鼠标消息
			ExMessage  m;
			peekmessage(&m, EX_MOUSE);
			flushmessage(EX_MOUSE);
			//限定鼠标范围
			if (( m.x > width ) && ( m.y > height ))
				return false;
			//判断消息类型
			int ju = 0;
			switch (m.message)
			{
				//鼠标移动
			case  WM_MOUSEMOVE:
				{
					//保存旧的逻辑坐标
					int old_mouse_position_x = mouse_position_x;
					int old_mouse_position_y = mouse_position_y;

					//更新鼠标位置
					mouse_position_x = m.x;
					mouse_position_y = m.y;
					//转化为逻辑坐标
					mouse_position_x = mouse_position_x - origin_x;
					mouse_position_y = origin_y - mouse_position_y;

					if (( old_mouse_position_x == mouse_position_x ) && ( old_mouse_position_y == mouse_position_y ))
						ju = 0;//鼠标没动
					else
						ju = 1;
					break;
				}

				//双击鼠标左键
			case  WM_LBUTTONDBLCLK:
				{
					if (( xasp > 0.05 ) && ( yasp > 0.05 ))
					{
						// 1. 计算鼠标点在当前逻辑坐标系中的坐标
						float logic_x = ( m.x - origin_x ) * xasp;
						float logic_y = -( m.y - origin_y ) * yasp;

						// 2. 缩放
						xasp *= 0.5f;
						yasp *= 0.5f;

						// 3. 计算新的原点，使鼠标点放大后仍在屏幕中心
						origin_x = m.x - logic_x / xasp;
						origin_y = m.y + logic_y / yasp;
					}
					// 更新鼠标位置
					mouse_position_x = m.x;
					mouse_position_y = m.y;
					// 转化为逻辑坐标
					mouse_position_x = mouse_position_x - origin_x;
					mouse_position_y = origin_y - mouse_position_y;

					ju = 2;
					break;
				}
				//双击鼠标右键
			case  WM_RBUTTONDBLCLK:
				{
					// 缩小（放大坐标系），以鼠标点为中心
					xasp *= 2.0f;
					yasp *= 2.0f;

					// 计算鼠标点在当前逻辑坐标系中的坐标
					float logic_x = ( m.x - origin_x ) * xasp / 2.0f; // 注意此处用旧的 xasp
					float logic_y = -( m.y - origin_y ) * yasp / 2.0f;

					// 计算新的原点，使鼠标点缩小后仍在屏幕中心
					origin_x = m.x - logic_x / xasp;
					origin_y = m.y + logic_y / yasp;

					// 更新鼠标位置
					mouse_position_x = m.x;
					mouse_position_y = m.y;
					mouse_position_x = mouse_position_x - origin_x;
					mouse_position_y = origin_y - mouse_position_y;

					ju = 3;
					break;
				}
				//单击鼠标中间
			case   WM_MBUTTONUP:
				{
					reset_originxy();
					//更新鼠标位置
					mouse_position_x = m.x;
					mouse_position_y = m.y;
					//转化为逻辑坐标
					mouse_position_x = mouse_position_x - origin_x;
					mouse_position_y = origin_y - mouse_position_y;
					ju = 4;
					break;
				}
				//默认匹配
			default:
				{
					ju = 0;
				}
			}

			return ju;
		}
		void Plot_position(float x, float y, COLORREF color = BLUE)
		{
			//变为逻辑坐标
			setaspectratio(1, -1);//设置x轴向右为正，y轴向上为正。
			setlinecolor(color);//设置画线颜色
			setfillcolor(color);//设置填充颜色
			setlinestyle(PS_DASH);
			//向两个坐标轴做垂线
			line(int(x), int(y), int(x), 0);
			line(int(x), int(y), 0, int(y));
			solidcircle(x, y, 2);

			//转变为物理坐标
			setaspectratio(1, 1);//设置x轴向右为正，y轴向下为正。
			//计算物理坐标下的位置
			int xx = x;
			int yy = -1 * ( y + 15 ); //使显示的位置向上偏离15个像素
			//显示坐标轴的最大度量值，字符串显示需要在物理坐标下才能正常显示
			wchar_t str[64];//文字在物理坐标下才能正常显示
			swprintf_s(str, L"(%.2f,%.2f)", float(x * xasp), float(y * yasp));
			settextstyle(6, 0, _T("Courier"));	// 设置字体
			settextcolor(color);//文字颜色
			outtextxy(xx, yy, str);

		}
		char Get_keybord()
		{
			if (_kbhit())
				return _getch();
			else
				return ' ';
		}


	}myplot;

	//初始化画布大小
	void initplot(const int width, const int height)
	{
		myplot.init(width, height);
	}

	//功 能：将坐标(x,y)绘制在画布上
	//x[]横坐标数组，y[]纵坐标数组，(x[i],y[i])是一对坐标
	//xasp0:横坐标缩放倍数，yasp0:纵坐标缩放倍数，color:颜色
	void plot(const float* x, const float* y, int data_size, COLORREF color = BLACK, float xasp0 = 1.0, float yasp0 = 1.0)
	{
		myplot.Plot(x, y, data_size, color, xasp0, yasp0);
	}

	//功 能：将采样率为Fs的信号绘制在画布上
	//data[]是信号幅值数据，data_size为采样个数，Fs:采样频率
	//start_x表示信号从横坐标start_x位置绘画
	void plot(const float* data, size_t data_size, size_t Fs, COLORREF color = BLACK, float start_x = 0, float xasp0 = 1.0, float yasp0 = 1.0)
	{
		float* x = new float[data_size];
		x[0] = start_x;
		for (int i = 1; i < data_size; i++)
			x[i] = x[i - 1] + 1.0 / Fs;
		myplot.Plot(x, data, data_size, color, xasp0, yasp0);
		delete[] x;
	}

	//清空绘画区域
	void clearplot()
	{
		myplot.clear();
	}


	//释放绘画的对象内存空间
	//直接关闭绘图窗口
	void poltrelease()
	{
		myplot.release();
	}

	//功 能：获取到的鼠标信息
	//返回值	0 无消息
	//			1 鼠标移动
	//			2 双击鼠标左键
	//			3 双击鼠标右键
	//			4 单击鼠标中建
	int get_Mouse_Message()
	{
		return myplot.Get_Mouse_Message();

	}

	//功 能:返回键盘输入
	//无输入返回0；
	char get_keybord()
	{

		if (_kbhit())
			return _getch();
		else
			return 0;
	}

	//返回鼠标位置信息
	//x,y都是引用传递，会改变值
	void get_mouse_position(int& x, int& y)
	{
		get_Mouse_Message();
		x = myplot.mouse_position_x;
		y = myplot.mouse_position_y;
	}
	//将坐标信息绘制到画布上
	void plot_position(float x, float y, COLORREF color = BLUE)
	{
		myplot.Plot_position(x, y, color);
	}

};
#endif //PLOT_H