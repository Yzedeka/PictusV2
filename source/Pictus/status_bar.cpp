#include "status_bar.h"
#include "theme.h"

#include <wx/dcbuffer.h>
#include <wx/sizer.h>

#include <algorithm>

namespace App {
	namespace {
		const int StatusBarHeight = 24;
		const int FieldBorder = 6;
	}

	StatusBar::StatusBar(wxWindow* parent):
		wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE | wxTAB_TRAVERSAL)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		SetDoubleBuffered(true);
		SetMinSize(wxSize(-1, StatusBarHeight));

		auto* sizer = new wxBoxSizer(wxHORIZONTAL);
		for (int i = 0; i < 7; ++i) {
			auto* label = new wxStaticText(
				this,
				wxID_ANY,
				wxEmptyString,
				wxDefaultPosition,
				wxDefaultSize,
				wxST_NO_AUTORESIZE | wxST_ELLIPSIZE_END);
			label->SetMinSize(wxSize(0, -1));
			m_fields.push_back(label);

			const int proportion = (i == 1) ? 1 : 0;
			sizer->Add(
				label,
				wxSizerFlags(proportion)
					.Align(wxALIGN_CENTER_VERTICAL)
					.Border(wxLEFT | wxRIGHT, FieldBorder));
		}
		SetSizer(sizer);

		Bind(wxEVT_PAINT, &StatusBar::OnPaint, this);
		Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
	}

	void StatusBar::SetStatusText(const std::string& text, int field) {
		if (field < 0 || field >= static_cast<int>(m_fields.size())) {
			return;
		}
		const wxString value = wxString::FromUTF8(text.c_str());
		if (m_fields[field]->GetLabel() != value) {
			m_fields[field]->SetLabel(value);
			m_fields[field]->Refresh(false);
		}
	}

	void StatusBar::SetStatusWidths(int count, const int* widths) {
		count = std::min<int>(count, static_cast<int>(m_fields.size()));
		for (int i = 0; i < count; ++i) {
			if (widths != nullptr && widths[i] > 0) {
				m_fields[i]->SetMinSize(wxSize(std::max(0, widths[i] - FieldBorder * 2), -1));
			}
			else {
				m_fields[i]->SetMinSize(wxSize(0, -1));
			}
		}
		Layout();
	}

	bool StatusBar::Show(bool show) {
		const bool result = wxPanel::Show(show);
		if (GetParent() != nullptr) {
			GetParent()->Layout();
		}
		return result;
	}

	void StatusBar::OnPaint(wxPaintEvent&) {
		wxAutoBufferedPaintDC dc(this);
		const wxRect client = GetClientRect();
		const wxColour background = GetBackgroundColour();

		dc.SetPen(*wxTRANSPARENT_PEN);
		dc.SetBrush(wxBrush(background));
		dc.DrawRectangle(client);

		const int delta = Win::IsDarkMode() ? 25 : -35;
		auto adjust = [delta](unsigned char value) -> unsigned char {
			const int adjusted = static_cast<int>(value) + delta;
			return static_cast<unsigned char>(std::clamp(adjusted, 0, 255));
		};
		const wxColour border(
			adjust(background.Red()),
			adjust(background.Green()),
			adjust(background.Blue()));
		dc.SetPen(wxPen(border, 1));
		dc.DrawLine(0, 0, client.GetWidth(), 0);
	}
}
