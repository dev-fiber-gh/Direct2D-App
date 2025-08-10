/*
This C++ project was created for academic purposes to demonstrate the practical use of Direct2D and Windows Imaging Component (WIC) APIs for loading and rendering images in a Windows application. The implementation showcases how to initialize and utilize core interfaces such as ID2D1Factory, IWICImagingFactory, ID2D1HwndRenderTarget, IWICBitmapDecoder, IWICBitmapScaler, IWICFormatConverter, ID2D1Bitmap, ID2D1BitmapBrush, and related components. The project illustrates the complete pipeline from image file loading and format conversion to scaling and rendering using Direct2D, providing a clear example of 2D graphics programming in native C++. It is intended as an educational resource to help students understand the integration of Direct2D with WIC for efficient image manipulation and display.
*/


#include <cmath>

#include <d2d1.h>
#include <wincodec.h>
#include <d2d1helper.h>


#pragma comment( lib, "d2d1.lib" )
#pragma comment( lib, "Windowscodecs.lib" )


const float Divide = 1;
unsigned FrameCount;


enum Errors
{
	COMError = 1,
	RegisterClassExError,
	CreateWindowError,
	WICImagingFactoryError,
	D2D1CreateFactoryError,
	DecoderError,
	DecoderNULLError,
	GetFrameCountError,
	GetFrameError,
	GetFrameNULLError,
	GetFrameSizeError,
	CreateBitmapScalerError,
	CreateBitmapScalerNULLError,
	GetScaledFrameError,
	GetScaledFrameSizeError,
	CreateFormatConverterError,
	CreateFormatConverterNULLError,
	ConverterInitializationError,
	CreateDeviceResourcesError,
	CreateBitmapFromWicBitmapError,
	CreateBitmapFromWicBitmapNULLError,
	CreateBitmapBrushError,
	CreateBitmapBrushNULLError,
	CreateDeviceResourcesError2,
	CreateBitmapFromWicBitmapError2,
	CreateBitmapFromWicBitmapNULLError2,
	CreateBitmapBrushError2,
	CreateBitmapBrushNULLError2,
	DWriteCreateFactoryError,
	CreateTextFormatError,
	CreateDeviceResourcesError_Render,
	CreateHwndRenderTargetError,
	GetClientRectError
};
typedef struct
{
	D2D1_RECT_F rect;
	D2D1_POINT_2F center;
}G_Object;


HWND hwnd;
ID2D1Factory*          pD2Factory = NULL;
IWICImagingFactory*    pImageFactory = NULL;
ID2D1Bitmap*           pBitmap = NULL;
IWICBitmapScaler*      pScaler = NULL;
IWICBitmapDecoder*     pDecoder = NULL;
IWICFormatConverter*   pConverter = NULL;
IWICBitmapFrameDecode* pFrame = NULL;
ID2D1BitmapBrush*      pBitmapBrush = NULL;
ID2D1HwndRenderTarget* pRenderTarget = NULL;
G_Object obj;
D2D1_MATRIX_3X2_F translation;

void Translation(D2D1_MATRIX_3X2_F& tr, const float x, const float y)
{
	tr._31 = x; tr._32 = y;
}

D2D1_PIXEL_FORMAT PixelFormat()
{
	D2D1_PIXEL_FORMAT pixelFormat;

	pixelFormat.format = DXGI_FORMAT_UNKNOWN;
	pixelFormat.alphaMode = D2D1_ALPHA_MODE_UNKNOWN;

	return pixelFormat;
}
void RenderTargetProperties(D2D1_RENDER_TARGET_PROPERTIES* p)
{
	p->type = D2D1_RENDER_TARGET_TYPE_DEFAULT;
	p->pixelFormat = PixelFormat();
	p->dpiX = 0.0;
	p->dpiY = 0.0;
	p->usage = D2D1_RENDER_TARGET_USAGE_NONE;
	p->minLevel = D2D1_FEATURE_LEVEL_DEFAULT;

	return;
}
void HwndRenderTargetProperties(HWND hwnd, D2D1_HWND_RENDER_TARGET_PROPERTIES* hwndRenderTargetProperties, D2D1_SIZE_U* size)
{
	hwndRenderTargetProperties->hwnd = hwnd;
	hwndRenderTargetProperties->pixelSize = *size;
	//hwndRenderTargetProperties->presentOptions = D2D1_PRESENT_OPTIONS_IMMEDIATELY;

	return;
}


HRESULT CreateDeviceResources()
{
	HRESULT hr = S_OK;

	if (!pRenderTarget)
	{
		RECT rc;
		hr = GetClientRect(hwnd, &rc);

		if (SUCCEEDED(hr))
		{
			D2D1_SIZE_U size;
			size.height = rc.bottom - rc.top;
			size.width = rc.right - rc.left;

			D2D1_HWND_RENDER_TARGET_PROPERTIES hwndrenderTargetProperties;
			HwndRenderTargetProperties(hwnd, &hwndrenderTargetProperties, &size);

			D2D1_RENDER_TARGET_PROPERTIES p;
			RenderTargetProperties(&p);

			hr = pD2Factory->CreateHwndRenderTarget(&p, &hwndrenderTargetProperties, &pRenderTarget);
			if (FAILED(hr))
				exit(CreateHwndRenderTargetError);
		}
		else exit(GetClientRectError);
	}

	return hr;
}


void LoadBitmapFile(const WCHAR* szFileName)
{
	HRESULT hr = S_OK;
	UINT Width, Height;


	///Decoder
	hr = pImageFactory->CreateDecoderFromFilename(
		szFileName,                      // Image to be decoded
		NULL,							 // Do not prefer a particular vendor
		GENERIC_READ,                    // Desired read access to the file
		WICDecodeMetadataCacheOnDemand,  // Cache metadata when needed
		&pDecoder                        // Pointer to the decoder
	);
	if (FAILED(hr)) {
		exit(DecoderError);
	}
	if (pDecoder == NULL)
		exit(DecoderNULLError);


	///Frame count
	hr = pDecoder->GetFrameCount(&FrameCount);
	if (FAILED(hr))
		exit(GetFrameCountError);


	///Frame
	hr = pDecoder->GetFrame(0, &pFrame);
	if (FAILED(hr))
		exit(GetFrameError);
	if (pFrame == NULL)
		exit(GetFrameNULLError);

    
	///Original frame resolution
	hr = pFrame->GetSize(&Width, &Height);
	if (FAILED(hr))
		exit(GetFrameSizeError);


	///Scale frame
	hr = pImageFactory->CreateBitmapScaler(&pScaler);
	if (FAILED(hr))
		exit(CreateBitmapScalerError);
	if (pScaler == NULL)
		exit(CreateBitmapScalerNULLError);

	hr = pScaler->Initialize(
		pFrame,							  // Bitmap source to scale.
		(unsigned)(Width / Divide),       // Scale width.
		(unsigned)(Height / Divide),      // Scale height.
		WICBitmapInterpolationModeFant);  // Use Fant mode interpolation.

	if (FAILED(hr))
		exit(GetScaledFrameError);


	///Scaled frame resolution
	hr = pScaler->GetSize(&Width, &Height);
	if (FAILED(hr))
		exit(GetScaledFrameSizeError);


	///Converter
	//Format convert the frame to 32bppPBGRA
	hr = pImageFactory->CreateFormatConverter(&pConverter);
	if (FAILED(hr))
		exit(CreateFormatConverterError);
	if (pConverter == NULL)
		exit(CreateFormatConverterNULLError);

	hr = pConverter->Initialize(
		pScaler,						 // Input bitmap to convert
		GUID_WICPixelFormat32bppPBGRA,   // Destination pixel format
		WICBitmapDitherTypeNone,         // Specified dither pattern
		NULL,                            // Specify a particular palette 
		0.f,                             // Alpha threshold
		WICBitmapPaletteTypeCustom       // Palette translation type
	);
	if (FAILED(hr))
		exit(ConverterInitializationError);


	///Rendertarget check
	hr = CreateDeviceResources();
	if (FAILED(hr))
		exit(CreateDeviceResourcesError);


	///Bitmap
	hr = pRenderTarget->CreateBitmapFromWicBitmap(pConverter, NULL, &pBitmap);
	if (FAILED(hr))
		exit(CreateBitmapFromWicBitmapError);
	if (pBitmap == NULL)
		exit(CreateBitmapFromWicBitmapNULLError);


	///Brush
	hr = pRenderTarget->CreateBitmapBrush(pBitmap, NULL, NULL, &pBitmapBrush);
	if (FAILED(hr))
		exit(CreateBitmapBrushError);
	if (pBitmapBrush == NULL)
		exit(CreateBitmapBrushNULLError);


	obj.rect.left = 0;
	obj.rect.top = 0;
	obj.rect.right = Width;
	obj.rect.bottom = Height;

	obj.center.x = obj.rect.right / 2;
	obj.center.y = obj.rect.bottom / 2;

	pBitmap->Release();

	pFrame->Release();
	pScaler->Release();
	pDecoder->Release();

	return;
}
void LoadFiles()
{
	LoadBitmapFile(L"image.png");
}



HRESULT OnRender()
{
	HRESULT hr = S_OK;


	///Rendertarget check
	hr = CreateDeviceResources();
	if (FAILED(hr))
		exit(CreateDeviceResourcesError_Render);


	///Render
	if (SUCCEEDED(hr) && !(pRenderTarget->CheckWindowState() & D2D1_WINDOW_STATE_OCCLUDED))
	{
		pRenderTarget->BeginDraw();
		pRenderTarget->Clear(0);

		Translation(translation, 0, 0);
		pRenderTarget->SetTransform(translation);
		pRenderTarget->FillRectangle(&obj.rect, pBitmapBrush);

		hr = pRenderTarget->EndDraw(NULL, NULL);

		InvalidateRect(hwnd, 0, 0);
	}

	return hr;
}



void LoadFactories()
{
	HRESULT hr;

	hr = CoCreateInstance(
		CLSID_WICImagingFactory1,
		NULL,
		CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(&pImageFactory)
	);

	if (FAILED(hr))
		exit(WICImagingFactoryError);

	hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &pD2Factory);

	if (FAILED(hr))
		exit(D2D1CreateFactoryError);

	LoadFiles();
}
void UnitFactories()
{
	//SafeRelease(pImageFactory);
	//SafeRelease(pDirect2dFactory);
}



void OnResize(UINT width, UINT height)
{
	if (pRenderTarget)
	{
		D2D1_SIZE_U s;
		s.height = height;
		s.width = width;

		pRenderTarget->Resize(&s);
	}
}
LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT result = 0;

	switch (message)
	{
		case WM_SIZE:
		{
			OnResize(LOWORD(lParam), HIWORD(lParam));
			break;
		}

		case WM_DESTROY:
		{
			PostQuitMessage(0);
			break;
		}

		default:
		{
			break;
		}
	}

	result = DefWindowProc(hwnd, message, wParam, lParam);

	return result;
}
void Initialize(HINSTANCE hInstance)
{
	HRESULT hr;


	///Window class
	WNDCLASSEX wcex = { sizeof(WNDCLASSEX) };
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = sizeof(LONG_PTR);
	wcex.hInstance = hInstance;
	wcex.hIcon = NULL;
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground = NULL;
	wcex.lpszMenuName = NULL;
	wcex.lpszClassName = "Direct2D App";
	wcex.hIconSm = NULL;

	hr = RegisterClassEx(&wcex);
	if (FAILED(hr))
		exit(RegisterClassExError);


	///Window
	hwnd = CreateWindow(
		"Direct2D App",
		"Direct2D App",
		WS_OVERLAPPEDWINDOW | WS_VISIBLE,
		//WS_EX_TOPMOST | WS_POPUP | WS_VISIBLE,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		640,
		480,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	hr = hwnd ? S_OK : E_FAIL;
	if (FAILED(hr))
		exit(CreateWindowError);
}


int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR pszCmdLine, int nCmdShow)
{
	translation._11 = 1.0;
	translation._12 = 0.0;
	translation._21 = 0.0;
	translation._22 = 1.0;

	
	HRESULT hr = CoInitialize(NULL);
	if (!SUCCEEDED(hr))
		exit(COMError);

	Initialize(hInstance);

	LoadFactories();


	BOOL fRet;
	MSG msg;

	// Main message loop:
	while ((fRet = GetMessage(&msg, NULL, 0, 0)) != 0)
	{
		if (fRet == -1)
			break;
		else
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		OnRender();
	}


	UnitFactories();
	CoUninitialize();


	return 0;
}

