#pragma once
#include <string>
#include <string_view>
namespace Notification
{
	/**
		
		Successfully <copied/moved/deleted> <num> items!
			---------  			---------
			| Open  |  			| Dismiss|    
			---------  			---------
	*/
	void SendSuccess(std::wstring_view prompt, std::wstring const& destination);

	/**
		<copied/moved/deleted> <num> / <total>  items!
			---------   ---------  ---------
			| Open  |   | Retry |  | Dismiss |
			---------   ---------  ---------
	*/
	void SendFailed(std::wstring_view prompt, std::wstring const& destination);
};



