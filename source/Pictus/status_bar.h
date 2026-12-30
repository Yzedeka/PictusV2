#ifndef PICTUS_STATUS_BAR_H
#define PICTUS_STATUS_BAR_H

#include <wx/panel.h>
#include <wx/stattext.h>
#include <string>
#include <vector>

namespace App {
	// A dark-theme friendly status bar. The native Windows status bar ignores
	// custom colours when themed, so the viewer uses this small custom panel
	// instead. It exposes the same minimal API used by Viewer.
	class StatusBar : public wxPanel {
	public:
		explicit StatusBar(wxWindow* parent);

		void SetStatusText(const std::string& text, int field);
		void SetStatusWidths(int count, const int* widths);

		bool Show(bool show = true) override;

	private:
		void OnPaint(wxPaintEvent& evt);

		std::vector<wxStaticText*> m_fields;
	};
}

#endif
